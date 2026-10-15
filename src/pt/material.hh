#pragma once

namespace pt
{
	struct ray;
	struct hit_record;
	struct vec4;

	struct material
	{
		bool scatter(ray const& r, hit_record const& hit, vec4& col, ray& scattered);
	};
}