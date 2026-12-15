#include "camera.hh"
#include "bvh_tree.hh"
#include "core/os.hh"
#include "core/time.hh"
#include "hit_record.hh"
#include "hittable.hh"
#include "hittable_group.hh"
#include "material.hh"
#include "math/math.hh"
#include "math/range.hh"
#include "math/ray.hh"
#include "math/trig.hh"
#include "math/vec4.hh"

#include <cstdlib>
#include <cstring>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <time.h>

#include <string.hh>
#include <vector.hh>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>

namespace pt
{
	namespace
	{
		float linear_to_gamma(float v)
		{
			if (v > 0.f)
				return sqrt(v);

			return 0.f;
		}

		void write_color(uint8_t* buf, uint32_t& off, vec4 col)
		{
			static range const r {0.f, 1.0f};

			float cr = r.clamp(col.x);
			float cg = r.clamp(col.y);
			float cb = r.clamp(col.z);
			float ca = 1.0f;

			memcpy(buf + off, &cr, sizeof(cr));
			off += sizeof(cr);
			memcpy(buf + off, &cg, sizeof(cg));
			off += sizeof(cg);
			memcpy(buf + off, &cb, sizeof(cb));
			off += sizeof(cb);
			memcpy(buf + off, &ca, sizeof(ca));
			off += sizeof(ca);
		}

		void merge_tex(uint8_t* buf, uint8_t* buf2, uint32_t dst_buf_size,
		               uint32_t start_off, uint32_t stride)
		{
			static range const range {0.f, 1.0f};

			uint32_t off {start_off};
			uint32_t off2 {0};

			while (off < dst_buf_size)
			{
				float* r = (float*)(buf + off);
				float* r2 = (float*)(buf2 + off2);
				*r = range.clamp(*r + *r2);
				off += sizeof(float);
				off2 += sizeof(float);

				float* g = (float*)(buf + off);
				float* g2 = (float*)(buf2 + off2);
				*g = range.clamp(*g + *g2);
				off += sizeof(float);
				off2 += sizeof(float);

				float* b = (float*)(buf + off);
				float* b2 = (float*)(buf2 + off2);
				*b = range.clamp(*b + *b2);
				off += sizeof(float);
				off2 += sizeof(float);

				float* a = (float*)(buf + off);
				float* a2 = (float*)(buf2 + off2);
				*a = *a + *a2; // range.clamp(*a + *a2);
				off += sizeof(float);
				off2 += sizeof(float);

				off += stride - (4 * sizeof(float));
			}
		}

		template <typename T>
		void shuffle(mc::vector<T>& vec)
		{
			for (uint32_t i {0}; i < vec.size() - 1; ++i)
			{
				int idx = (int)math::rand(i, vec.size() - 1);
				vec.swap(i, idx);
			}
		}
	}

	camera::~camera()
	{
		for (uint32_t i {0}; i < processes.size(); ++i)
			processes[i].thread.join();
	}

	void camera::init(desc const& d)
	{
		this->d = d;
		img_ratio = d.width / (float)d.height;

		this->w = d.center.sub3(d.look_at).norm3();
		u = d.up.cross3(this->w).norm3();
		v = this->w.cross3(u);

		vp_h = 2.0 * tanf(rad(d.fov) / 2) * d.focus_dist;
		vp_w = vp_h * img_ratio;

		vp_u = u.mul3(vp_w);
		vp_v = v.mul3(-vp_h);
		pixel_du = vp_u.div3(d.width);
		pixel_dv = vp_v.div3(d.height);
		vp_ul = d.center.sub3(this->w.mul3(d.focus_dist))
		            .sub3(vp_u.div3(2))
		            .sub3(vp_v.div3(2));
		pixel_00 = vp_ul.add3(pixel_du.add3(pixel_dv).div3(2));

		float defocus_rad = d.focus_dist * tanf(rad(d.defocus_angle / 2.0));
		defocus_du = u.mul3(defocus_rad);
		defocus_dv = v.mul3(defocus_rad);

		if (preview)
			this->d.samples = 1;
		sample_scale = 1.f / this->d.samples;

		max_depth = 50;

		render_start = time::now();
		render_end.store(render_start);

		uint32_t jobs_cnt = ((d.width * d.height) / max_pixels_by_job) + 1;
		stride = jobs_cnt;
		jobs_id.store(0);
		jobs.clear();
		jobs.reserve(jobs_cnt * this->d.samples);

		for (uint32_t s {0}; s < this->d.samples; ++s)
		{
			for (uint32_t i {0}; i < jobs_cnt; ++i)
			{
				render_job job {i % d.width, i / d.width};
				jobs.emplace_back(static_cast<render_job&&>(job));
			}
		}
		shuffle(jobs);

		if (buf)
			delete[] buf;

		buf = new uint8_t[d.width * d.height * 4 * sizeof(float)];
		memset(buf, 0, d.width * d.height * 4 * sizeof(float));

		total_time.store(0);
		pixel_count.store(0);
		stop.store(false);
	}

	void camera::render(bvh_tree const& bvh, mc::array_view<hittable*> world)
	{
		uint32_t thread_count = os::thread_count();
		thread_count = thread_count == 1 ? thread_count : thread_count - 1;

		struct user_data
		{
			bvh_tree const&           bvh;
			mc::array_view<hittable*> world;
		};

		user_data* data = new user_data(bvh, world);

		render_start = time::now();

		processes.reserve(thread_count);
		for (uint64_t th {0}; th < thread_count; ++th)
		{
			mt_process& proc = processes.emplace_back();
			proc.thread = thread(
				"Rendering",
				[data, this]([[maybe_unused]] void* ud)
				{
					mc::array_view<hittable*> wrld = data->world;

					uint32_t th_id = (uint32_t)ud;
					srand(::time(nullptr) + ((uint64_t)ud * 10));
					// math::init_random();
					processes[th_id].buf =
						new uint8_t[max_pixels_by_job * 4 * sizeof(float)];

					struct coord
					{
						uint32_t x {0};
						uint32_t y {0};
					};
					uint32_t id = jobs_id.fetch_add(1);
					while (id < jobs.size())
					{
						render_job& j = jobs[id];
						memset(processes[th_id].buf, 0,
					           max_pixels_by_job * 4 * sizeof(float));
						uint32_t off {0};

						coord c {j.start_x, j.start_y};
						while (c.y < d.height)
						{
							time::stamp start = time::now();
							if (stop.load())
								return 1;

							ray  ray {get_ray(c.x, c.y)};
							vec4 ray_col = ray_color(ray, data->bvh, wrld, 0);
							vec4 col;
							col = col.add3(ray_col.mul3(sample_scale));
							pixel_count.fetch_add(1);
							float crt_time = total_time.load();
							while (!total_time.compare_exchange(
								crt_time,
								crt_time + time::elapsed_sec(start, time::now())))
							{
							}
							render_end.store(time::now());

							write_color(processes[th_id].buf, off, col);

							c.x += stride;
							c.y += c.x / d.width;
							c.x = c.x % d.width;
						}

						l.lock();
						merge_tex(buf, processes[th_id].buf,
					              d.width * d.height * 4 * sizeof(float),
					              (j.start_x + j.start_y * d.width) * 4 * sizeof(float),
					              stride * 4 * sizeof(float));
						l.unlock();
						id = jobs_id.fetch_add(1);
					}

					delete processes[th_id].buf;

					return 0;
				},
				(void*)th);
		}
	}

	void camera::stop_render()
	{
		stop.store(true);

		for (uint32_t i {0}; i < processes.size(); ++i)
			processes[i].thread.join();

		processes.clear();
	}

	void camera::save_to_file(mc::string_view filename)
	{
		uint8_t* rgb_buf = new uint8_t[d.width * d.height * 3];

		for (uint32_t j {0}; j < d.height; ++j)
		{
			for (uint32_t i {0}; i < d.width; ++i)
			{
				static range const range {0.f, 0.999f};

				float* px = (float*)(buf + (((j * d.width) + i) * sizeof(float) * 4));

				uint8_t r, g, b;
				r = (uint8_t)(256 * range.clamp(linear_to_gamma(*px)));
				g = (uint8_t)(256 * range.clamp(linear_to_gamma(*(px + 1))));
				b = (uint8_t)(256 * range.clamp(linear_to_gamma(*(px + 2))));

				rgb_buf[(j * d.width * 3) + (i * 3) + 0] = r;
				rgb_buf[(j * d.width * 3) + (i * 3) + 1] = g;
				rgb_buf[(j * d.width * 3) + (i * 3) + 2] = b;
			}
		}

		stbi_write_png(filename.data(), d.width, d.height, 3, rgb_buf,
		               sizeof(uint8_t) * 3 * d.width);

		delete[] rgb_buf;
	}

	ray camera::get_ray(uint32_t x, uint32_t y)
	{
		float off_x = 0;
		float off_y = 0;
		if (d.samples != 1)
		{
			off_x = math::rand() - 0.5;
			off_y = math::rand() - 0.5;
		}

		vec4 pixel_sample =
			pixel_00.add3(pixel_du.mul3(x + off_x)).add3(pixel_dv.mul3(y + off_y));

		vec4 orig = d.defocus_angle <= 0 ? d.center : defocus_disk_sample();

		return {orig, pixel_sample.sub3(orig)};
	}

	vec4 camera::defocus_disk_sample()
	{
		vec4 v = math::vec_rand_disk();

		return d.center.add3(defocus_du.mul3(v.x)).add3(defocus_dv.mul3(v.y));
	}

	vec4 camera::ray_color(ray r, bvh_tree const& bvh, mc::array_view<hittable*> world,
	                       uint32_t d)
	{
		if (d >= max_depth)
			return {0, 0, 0, 1};

		range      range {0.001, FLT_MAX};
		hit_record hit;

		if (bvh.hit(world, r, range, hit))
		{
			ray  scattered;
			vec4 col;
			if (hit.mat->scatter(r, hit, col, scattered))
			{
				if (d == 0 && preview)
					return col;
				return ray_color(scattered, bvh, world, d + 1).mul3(col);
			}
			return {0, 0, 0, 1};
		}

		vec4  norm_dir = r.dir.norm3();
		float a = 0.5 * (norm_dir.y + 1);
		vec4  grad1 = vec4(1, 1, 1).mul3(1 - a);
		vec4  grad2 = vec4(0.5, 0.7, 1).mul3(a);
		return grad1.add3(grad2);
	}
} // namespace pt