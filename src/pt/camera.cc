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
#include <thread>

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

			int32_t ir = (int)(256 * r.clamp(linear_to_gamma(col.x)));
			int32_t ig = (int)(256 * r.clamp(linear_to_gamma(col.y)));
			int32_t ib = (int)(256 * r.clamp(linear_to_gamma(col.z)));

			fprintf(f, "%i %i %i", ir, ig, ib);
		}

		void write_color(mc::string& str, vec4 col)
		{
			static range const r {0.f, 0.999f};

			int32_t ir = (int)(256 * r.clamp(linear_to_gamma(col.x)));
			int32_t ig = (int)(256 * r.clamp(linear_to_gamma(col.y)));
			int32_t ib = (int)(256 * r.clamp(linear_to_gamma(col.z)));

			char buf[15];
			snprintf(buf, 14, "%i %i %i", ir, ig, ib);
			str.append(buf);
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

		samples = 1000;
		sample_scale = 1.f / samples;

		max_depth = 50;
	}

	void camera::render(FILE* f, mc::vector<hittable> const& world)
	{
		struct mt_process
		{
			mc::string  result;
			std::thread thread;
		};

		uint32_t range = img_h / 16;

		mc::vector<mt_process> processes;
		processes.resize(16);
		for (uint32_t th {0}; th < 16; ++th)
		{
			uint32_t    start = th * range;
			uint32_t    end = th == 15 ? img_h : (th + 1) * range;
			mt_process& proc = processes[th];
			proc.thread = std::thread(
				[&proc, &world, this](uint32_t h_start, uint32_t h_end)
				{
					proc.result.reserve(12 * img_w);
					for (uint32_t j {h_start}; j < h_end; ++j)
					{
						for (uint32_t i {0}; i < img_w; ++i)
						{
							vec4 col;

							for (uint32_t k {0}; k < samples; ++k)
							{
								ray ray {get_ray(i, j)};
								col = col.add3(ray_color(ray, world, 0));
							}
							col = col.mul3(sample_scale);
							write_color(proc.result, col);
							proc.result += "\t";
						}
						proc.result += "\n";
					}
				},
				start, end);
		}

		fprintf(f, "P3\n%u %u\n255\n", img_w, img_h);
		for (uint32_t th {0}; th < 16; ++th)
		{
			processes[th].thread.join();
			fprintf(f, "%s", processes[th].result.data());
		}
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