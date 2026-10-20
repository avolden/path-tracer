#pragma once

#include "math/sphere.hh"
#include "math/vec4.hh"

namespace pt
{
	struct ray;
	struct range;
	struct material;

	struct hit_record
	{
		vec4      p;
		vec4      n;
		float     t {0.f};
		material* mat;
		bool      front_face {false};

		void set_normal(ray const& r, vec4 normal);
	};

	struct hittable
	{
		enum class type
		{
			sphere
		};

		hittable(sphere const& s, material* mat);

		bool hit(ray const& r, range const& range, hit_record& hit) const;

		union
		{
			sphere s;
		};

		material* mat;

		type t;
	};
}