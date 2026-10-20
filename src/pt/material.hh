#pragma once

#include "math/vec4.hh"

namespace pt
{
	struct ray;
	struct hit_record;

	struct material
	{
		struct lambertian_params
		{
			vec4 albedo;
		};

		struct metal_params
		{
			vec4  albedo;
			float fuzz;
		};

		struct dielectric_params
		{
			float refr_val;
		};

		material(lambertian_params const& params);
		material(metal_params const& params);
		material(dielectric_params const& params);

		bool scatter(ray const& r, hit_record const& hit, vec4& col, ray& scattered);

		enum class type
		{
			lambertian,
			metal,
			dielectric
		};

		union
		{
			lambertian_params lambertian;
			metal_params      metal;
			dielectric_params dielectric;
		};

		type t;
	};
}