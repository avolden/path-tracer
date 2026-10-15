#include "camera.hh"
#include "hittable.hh"
#include "math/math.hh"
#include "math/range.hh"
#include "math/ray.hh"
#include "math/vec4.hh"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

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
	}

	camera::camera(uint32_t w, uint32_t h)
	{
		img_w = w;
		img_h = h;

		img_ratio = img_w / (float)img_h;
		vp_h = 2.0;
		vp_w = vp_h * img_ratio;
		focal_len = 1.0;

		center = {0, 0, 0, 0};
		vp_u = {vp_w, 0, 0, 1};
		vp_v = {0, -vp_h, 0, 1};
		pixel_du = vp_u.div3(img_w);
		pixel_dv = vp_v.div3(img_h);
		vp_ul = center.sub3({0, 0, focal_len}).sub3(vp_u.div3(2)).sub3(vp_v.div3(2));
		pixel_00 = vp_ul.add3(pixel_du.add3(pixel_dv).div3(2));

		samples = 1000;
		sample_scale = 1.f / samples;

		max_depth = 100;
	}

	void camera::render(FILE* f, mc::vector<hittable> const& world)
	{
		fprintf(f, "P3\n%u %u\n255\n", img_w, img_h);
		for (uint32_t j {0}; j < img_h; ++j)
		{
			printf("\rscanlines remaining: %3u", img_h - j);
			for (uint32_t i {0}; i < img_w; ++i)
			{
				vec4 col;

				for (uint32_t k {0}; k < samples; ++k)
				{
					ray ray {get_ray(i, j)};
					col = col.add3(ray_color(ray, world, 0));
				}
				col = col.mul3(sample_scale);

				write_color(f, col);
				if (i < img_w - 1)
					fputc('\t', f);
			}
			fputc('\n', f);
		}
	}

	ray camera::get_ray(uint32_t x, uint32_t y)
	{
		float off_x = math::rand() - 0.5;
		float off_y = math::rand() - 0.5;

		vec4 pixel_sample =
			pixel_00.add3(pixel_du.mul3(x + off_x)).add3(pixel_dv.mul3(y + off_y));

		return {center, pixel_sample.sub3(center)};
	}

	vec4 camera::ray_color(ray r, mc::vector<hittable> const& world, uint32_t d)
	{
		if (d >= max_depth)
			return {0, 0, 0, 1};

		range      range {0.001, FLT_MAX};
		hit_record hit;
		for (uint32_t i {0}; i < world.size(); ++i)
			if (world[i].hit(r, range, hit))
			{
				vec4 dir = hit.n.add3(math::vec_rand_unit());
				return ray_color({hit.p, dir}, world, d + 1).mul3(0.5);
			}

		vec4  norm_dir = r.dir.norm3();
		float a = 0.5 * (norm_dir.y + 1);
		vec4  grad1 = vec4(1, 1, 1).mul3(1 - a);
		vec4  grad2 = vec4(0.5, 0.7, 1).mul3(a);
		return grad1.add3(grad2);
	}
}