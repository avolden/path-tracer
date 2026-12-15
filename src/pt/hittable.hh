#pragma once

#include "bvh_node.hh"
#include "math/sphere.hh"

namespace pt
{
	struct aabb;
	struct hit_record;
	struct ray;
	struct range;
	struct material;

	struct hittable
	{
		enum class type
		{
			sphere,
			bvh
		};

		hittable(sphere const& s, material* mat);
		hittable(bvh_node const& node);

		bool hit(ray const& r, range const& range, hit_record& hit) const;

		aabb bounding_box() const;

		material* mat;

		union
		{
			sphere   s;
			bvh_node bvh;
		};

		type t;
	};
}