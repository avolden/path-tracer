#pragma once

#include "hittable.hh"
#include "math/vec4.hh"

#include <stdint.h>
#include <stdio.h>

#include <vector.hh>

namespace pt
{
	struct camera
	{
		camera(uint32_t w, uint32_t h);

		void render(FILE* f, mc::vector<hittable> const& world);

		ray  get_ray(uint32_t x, uint32_t y);
		vec4 ray_color(ray r, mc::vector<hittable> const& world, uint32_t d);

		uint32_t img_w;
		uint32_t img_h;
		float    img_ratio;
		float    vp_h;
		float    vp_w;
		float    focal_len;
		uint32_t samples;
		float    sample_scale;

		vec4 center;
		vec4 vp_u;
		vec4 vp_v;
		vec4 pixel_du;
		vec4 pixel_dv;
		vec4 vp_ul;
		vec4 pixel_00;

		uint32_t max_depth;
	};
}