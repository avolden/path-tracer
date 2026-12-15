#include "bvh_node.hh"
#include "hittable.hh"
#include "hittable_group.hh"

#include "log.hh"

#include <array_view.hh>
#include <function_ref.hh>
#include <sort.hh>

namespace pt
{
	namespace
	{
		template <uint32_t axis>
		bool aabb_compare(hittable*& a, hittable*& b)
		{
			range ra;
			range rb;
			if constexpr (axis == 0)
			{
				ra = a->bounding_box().x;
				rb = b->bounding_box().x;
			}
			else if constexpr (axis == 1)
			{
				ra = a->bounding_box().y;
				rb = b->bounding_box().y;
			}
			else
			{
				ra = a->bounding_box().z;
				rb = b->bounding_box().z;
			}

			return ra.min < rb.min;
		}
	}

	bvh_node::bvh_node(hittable_group& grp)
	: bvh_node(grp.children)
	{}

	bvh_node::bvh_node(mc::mut_array_view<hittable*> arr)
	{
		// bbox = objs[start]->bounding_box();
		for (uint32_t i {0}; i < arr.size(); ++i)
			bbox = aabb::merge(bbox, arr[i]->bounding_box());

		int32_t axis = 0;
		if (bbox.x.size() > bbox.y.size())
			axis = bbox.x.size() > bbox.z.size() ? 0 : 2;
		else
			axis = bbox.y.size() > bbox.z.size() ? 1 : 2;

		mc::function_ref comparator = axis == 0   ? aabb_compare<0>
		                              : axis == 1 ? aabb_compare<1>
		                                          : aabb_compare<2>;

		if (arr.size() == 1)
		{
			left = right = arr[0];
		}
		else if (arr.size() == 2)
		{
			left = arr[0];
			right = arr[1];
		}
		else
		{
			mc::sort(arr, comparator);

			uint32_t mid = arr.size() / 2;
			// TODO rethink the way hittable are stored and allocated
			left = new hittable(bvh_node({arr.data(), mid}));
			right = new hittable(bvh_node({arr.data() + mid, arr.size() - mid}));
		}
	}
}