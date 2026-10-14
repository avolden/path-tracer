#pragma once

#include "math/sphere.hh"
#include "math/vec4.hh"

namespace pt
{
	struct ray;
	struct range;

	struct hit_record
	{
		vec4  p;
		vec4  n;
		float t {0.f};
		bool  front_face {false};

		void set_normal(ray const& r, vec4 normal);
	};

	struct hittable
	{
		enum class type
		{
			sphere
		};

		hittable(sphere const& s);

		bool hit(ray const& r, range const& range, hit_record& hit) const;

		union
		{
			sphere s;
		};

		type t;
	};
}