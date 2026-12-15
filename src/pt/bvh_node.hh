#pragma once

#include <array_view.hh>
#include <stdint.h>


#include "math/aabb.hh"

namespace pt
{
	struct hittable;
	struct hittable_group;

	struct bvh_node
	{
		bvh_node() = default;
		bvh_node(hittable_group& grp);
		bvh_node(mc::mut_array_view<hittable*> arr);

		hittable* left {nullptr};
		hittable* right {nullptr};

		aabb bbox;
	};
}