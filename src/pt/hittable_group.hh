#pragma once

#include <vector.hh>

#include "math/aabb.hh"

namespace pt
{
	struct hittable;
	struct range;
	struct ray;
	struct hit_record;

	struct hittable_group
	{
		void add(hittable* h);

		bool hit(ray const& r, range const& range, hit_record& hit) const;

		mc::vector<hittable*> children;
		aabb                  bbox;
	};
}