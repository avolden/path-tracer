#include "camera.hh"
#include "hittable.hh"
#include "material.hh"
#include "math/math.hh"
#include "math/range.hh"
#include "math/ray.hh"
#include "math/trig.hh"
#include "math/vec4.hh"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include <string.hh>

namespace pt
{
	namespace
	{
		float linear_to_gamma(float f)
		{
			if (f > 0)
				return sqrtf(f);

			return 0;
		}

		void write_color(FILE* f, vec4 col)
		{
			static range const r {0.f, 0.999f};

			int32_t ir = (int)(256 * r.clamp(col.x));
			int32_t ig = (int)(256 * r.clamp(col.y));
			int32_t ib = (int)(256 * r.clamp(col.z));

			fprintf(f, " %i %i %i ", ir, ig, ib);
		}

		void write_color(mc::string& str, vec4 col)
		{
			static range const r {0.f, 0.999f};

			int32_t ir = (int)(256 * r.clamp(linear_to_gamma(col.x)));
			int32_t ig = (int)(256 * r.clamp(linear_to_gamma(col.y)));
			int32_t ib = (int)(256 * r.clamp(linear_to_gamma(col.z)));

			char buf[15];
			snprintf(buf, 14, " %i %i %i ", ir, ig, ib);
			str.append(buf);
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

		void merge_tex(uint8_t* buf, uint8_t* buf2, uint32_t w, uint32_t h)
		{
			static range const range {0.f, 1.0f};

			uint32_t off {0};

			for (uint32_t j {0}; j < h; ++j)
			{
				for (uint32_t i {0}; i < w; ++i)
				{
					float* r = (float*)(buf + off);
					float* r2 = (float*)(buf2 + off);
					*r = range.clamp(*r + *r2);
					off += sizeof(float);

					float* g = (float*)(buf + off);
					float* g2 = (float*)(buf2 + off);
					*g = range.clamp(*g + *g2);
					off += sizeof(float);

					float* b = (float*)(buf + off);
					float* b2 = (float*)(buf2 + off);
					*b = range.clamp(*b + *b2);
					off += sizeof(float);

					float* a = (float*)(buf + off);
					float* a2 = (float*)(buf2 + off);
					*a = range.clamp(*a + *a2);
					off += sizeof(float);
				}
			}
		}
	}

	camera::camera(uint32_t w, uint32_t h)
	{
		img_w = w;
		img_h = h;

		img_ratio = img_w / (float)img_h;
		center = {13, 2, 3, 0};
		look_at = {0, 0, 0, 0};
		up = {0, 1, 0, 1};
		this->w = center.sub3(look_at).norm3();
		u = up.cross3(this->w).norm3();
		v = this->w.cross3(u);

		defocus_angle = 0.6;
		focus_dist = 10;

		float fov = rad(20);
		vp_h = 2.0 * tanf(fov / 2) * focus_dist;
		vp_w = vp_h * img_ratio;

		vp_u = u.mul3(vp_w);
		vp_v = v.mul3(-vp_h);
		pixel_du = vp_u.div3(img_w);
		pixel_dv = vp_v.div3(img_h);
		vp_ul =
			center.sub3(this->w.mul3(focus_dist)).sub3(vp_u.div3(2)).sub3(vp_v.div3(2));
		pixel_00 = vp_ul.add3(pixel_du.add3(pixel_dv).div3(2));

		float defocus_rad = focus_dist * tanf(rad(defocus_angle / 2.0));
		defocus_du = u.mul3(defocus_rad);
		defocus_dv = v.mul3(defocus_rad);

		samples = 10;
		sample_scale = 1.f / samples;

		max_depth = 50;

		buf = new uint8_t[w * h * 4 * sizeof(float)];
		memset(buf, 0, w * h * 4 * sizeof(float));
	}

	camera::~camera()
	{
		for (uint32_t i {0}; i < processes.size(); ++i)
			processes[i].thread.join();
	}

	void camera::render(FILE* f, mc::vector<hittable> const& world)
	{
		uint32_t range = samples / 16;

		processes.reserve(16);
		for (uint32_t th {0}; th < 16; ++th)
		{
			uint32_t    count = th == 15 ? samples - range * 15 : range;
			mt_process& proc = processes.emplace_back();
			proc.thread = std::thread(
				[&proc, &world, this](uint32_t id, uint32_t samples_count)
				{
					srand(time(nullptr) + (id * 10));
					// math::init_random();
					proc.buf = new uint8_t[img_h * img_w * 4 * sizeof(float)];
					for (uint32_t k {0}; k < samples_count; ++k)
					{
						proc.off = 0;
						for (uint32_t j {0}; j < img_h; ++j)
						{
							for (uint32_t i {0}; i < img_w; ++i)
							{
								if (stop.load())
									return;
								vec4 col;
								ray  ray {get_ray(i, j)};
								col = col.add3(ray_color(ray, world, 0));
								col = col.mul3(sample_scale);

								write_color(proc.buf, proc.off, col);
							}
						}
						l.lock();
						merge_tex(buf, proc.buf, img_w, img_h);
						sample_count.fetch_add(1);
						l.unlock();
					}
				},
				th, count);
		}

		// for (uint32_t th {0}; th < 16; ++th)
		// 	processes[th].thread.join();

		// fprintf(f, "P3\n%u %u\n255\n", img_w, img_h);
		// for (uint32_t j {0}; j < img_h; ++j)
		// 	for (uint32_t i {0}; i < img_w; ++i)
		// 	{
		// 		vec4& col = ((vec4*)buf)[i + j * img_w];
		// 		col.x = linear_to_gamma(col.x);
		// 		col.y = linear_to_gamma(col.y);
		// 		col.z = linear_to_gamma(col.z);
		// 		write_color(f, ((vec4*)buf)[i + j * img_w]);
		// 	}
	}

	void camera::stop_render()
	{
		stop.store(true);
	}

	ray camera::get_ray(uint32_t x, uint32_t y)
	{
		float off_x = math::rand() - 0.5;
		float off_y = math::rand() - 0.5;

		vec4 pixel_sample =
			pixel_00.add3(pixel_du.mul3(x + off_x)).add3(pixel_dv.mul3(y + off_y));

		vec4 orig = defocus_angle <= 0 ? center : defocus_disk_sample();

		return {orig, pixel_sample.sub3(orig)};
	}

	vec4 camera::defocus_disk_sample()
	{
		vec4 v = math::vec_rand_disk();

		return center.add3(defocus_du.mul3(v.x)).add3(defocus_dv.mul3(v.y));
	}

	vec4 camera::ray_color(ray r, mc::vector<hittable> const& world, uint32_t d)
	{
		if (d >= max_depth)
			return {0, 0, 0, 1};

		range      range {0.001, FLT_MAX};
		hit_record hit;
		float      closest = range.max;
		bool       hit_done {false};
		for (uint32_t i {0}; i < world.size(); ++i)
		{
			if (world[i].hit(r, {range.min, closest}, hit))
			{
				hit_done = true;
				closest = hit.t;
			}
		}

		if (hit_done)
		{
			ray  scattered;
			vec4 col;
			if (hit.mat->scatter(r, hit, col, scattered))
				return ray_color(scattered, world, d + 1).mul3(col);
			return {0, 0, 0, 1};
		}

		vec4  norm_dir = r.dir.norm3();
		float a = 0.5 * (norm_dir.y + 1);
		vec4  grad1 = vec4(1, 1, 1).mul3(1 - a);
		vec4  grad2 = vec4(0.5, 0.7, 1).mul3(a);
		return grad1.add3(grad2);
	}
}