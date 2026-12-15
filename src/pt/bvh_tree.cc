#include "bvh_tree.hh"

#include "hit_record.hh"
#include "hittable.hh"
#include "math/ray.hh"

#include <stdint.h>

#include <function_ref.hh>
#include <sort.hh>
#include <vector.hh>

namespace pt
{
	namespace
	{
		template <uint32_t axis>
		bool aabb_compare(hittable const* a, hittable const* b)
		{
			vec4 ca = a->bounding_box().center();
			vec4 cb = b->bounding_box().center();

			if constexpr (axis == 0)
				return ca.x < cb.x;
			else if constexpr (axis == 1)
				return ca.y < cb.y;
			else
				return ca.z < cb.z;
		}
	}

	bvh_tree::node::node() {}

	bvh_tree::bvh_tree()
	: alloc {new uint8_t[1024 * 1024], 1024 * 1024}
	{}

	void bvh_tree::build(mc::array_view<hittable*> arr)
	{
		mc::vector<uint32_t> ids;
		ids.resize(arr.size());
		for (uint32_t i {0}; i < arr.size(); ++i)
			ids[i] = i;

		root = build_node(arr, ids);
	}

	bvh_tree::node* bvh_tree::build_node(mc::array_view<hittable*>    arr,
	                                     mc::mut_array_view<uint32_t> ids)
	{
		if (ids.size() == 1)
		{
			node* child = alloc.alloc<node>();
			child->t = node::type::leaf;
			child->leaf.id = ids[0];
			return child;
		}
		else if (ids.size() == 2)
		{
			node* child = alloc.alloc<node>();
			child->t = node::type::branch;
			child->branch.bbox =
				aabb::merge(arr[ids[0]]->bounding_box(), arr[ids[1]]->bounding_box());

			child->branch.left = alloc.alloc<node>();
			child->branch.left->t = node::type::leaf;
			child->branch.left->leaf.id = ids[0];

			child->branch.right = alloc.alloc<node>();
			child->branch.right->t = node::type::leaf;
			child->branch.right->leaf.id = ids[1];

			return child;
		}
		else
		{
			constexpr uint32_t buckets_len = 12;

			static struct
			{
				uint32_t hittable_cnt;
				aabb     bbox;
			} buckets[buckets_len];

			for (uint32_t i {0}; i < buckets_len; ++i)
			{
				buckets[i].hittable_cnt = 0;
				buckets[i].bbox = aabb();
			}

			float bucket_step {0.f};
			float bbox_min {0.f};

			node* child = alloc.alloc<node>();
			child->t = node::type::branch;
			child->branch.bbox = aabb();

			for (uint32_t i {0}; i < ids.size(); ++i)
				child->branch.bbox =
					aabb::merge(child->branch.bbox, arr[ids[i]]->bounding_box());

			int32_t axis = 0;
			if (child->branch.bbox.x.size() > child->branch.bbox.y.size())
			{
				if (child->branch.bbox.x.size() > child->branch.bbox.z.size())
				{
					axis = 0;
					bucket_step = child->branch.bbox.x.size() / buckets_len;
					bbox_min = child->branch.bbox.x.min;
				}
				else
				{
					axis = 2;
					bucket_step = child->branch.bbox.z.size() / buckets_len;
					bbox_min = child->branch.bbox.z.min;
				}
			}
			else if (child->branch.bbox.y.size() > child->branch.bbox.z.size())
			{
				axis = 1;
				bucket_step = child->branch.bbox.y.size() / buckets_len;
				bbox_min = child->branch.bbox.y.min;
			}
			else
			{
				axis = 2;
				bucket_step = child->branch.bbox.z.size() / buckets_len;
				bbox_min = child->branch.bbox.z.min;
			}

			auto comparator = [&arr, axis](uint32_t& a, uint32_t& b) -> bool
			{
				if (axis == 0)
					return aabb_compare<0>(arr[a], arr[b]);
				else if (axis == 1)
					return aabb_compare<1>(arr[a], arr[b]);
				else
					return aabb_compare<2>(arr[a], arr[b]);
			};

			mc::sort(ids, {comparator});

			uint32_t cur_bucket {0};
			for (uint32_t i {0}; i < ids.size(); ++i)
			{
				float hittable_center = arr[ids[i]]->bounding_box().center()[axis];
				while (hittable_center >= bbox_min + ((cur_bucket + 1) * bucket_step))
					cur_bucket = cur_bucket + 1;

				++buckets[cur_bucket].hittable_cnt;
				buckets[cur_bucket].bbox =
					aabb::merge(buckets[cur_bucket].bbox, arr[ids[i]]->bounding_box());
			}

			float best_cost = FLT_MAX;
			cur_bucket = 0;
			uint32_t split {0};
			for (uint32_t i {1}; i < buckets_len - 1; ++i)
			{
				aabb     b0;
				uint32_t c0 {0};
				for (uint32_t j {0}; j < i; ++j)
				{
					b0 = aabb::merge(b0, buckets[j].bbox);
					c0 += buckets[j].hittable_cnt;
				}

				aabb     b1;
				uint32_t c1 {0};
				for (uint32_t j {i}; j < buckets_len; ++j)
				{
					b1 = aabb::merge(b1, buckets[j].bbox);
					c1 += buckets[j].hittable_cnt;
				}

				if (!c0 || !c1)
					continue;

				float cost =
					(c0 * b0.volume() + c1 * b1.volume()) / child->branch.bbox.volume();
				if (cost < best_cost)
				{
					best_cost = cost;
					cur_bucket = i;
					split = 0;
					for (uint32_t j {0}; j < i; ++j)
						split += buckets[j].hittable_cnt;
				}
			}

			child->branch.left = build_node(arr, ids.subarr(0, split));
			child->branch.right = build_node(arr, ids.subarr(split, ids.size() - split));

			return child;
		}
	}

	bool bvh_tree::hit(mc::array_view<hittable*> arr, ray const& r, range const& range,
	                   hit_record& hit) const
	{
		return hit_node(root, arr, r, range, hit);
	}

	bool bvh_tree::hit_node(node* n, mc::array_view<hittable*> arr, ray const& r,
	                        range const& range, hit_record& hit) const
	{
		switch (n->t)
		{
			case node::type::leaf:
			{
				hittable* obj = arr[n->leaf.id];
				return obj->hit(r, range, hit);
			}
			case node::type::branch:
			{
				if (r.intersects(n->branch.bbox, range))
				{
					bool hit_left = hit_node(n->branch.left, arr, r, range, hit);
					bool hit_right =
						hit_node(n->branch.right, arr, r,
					             {range.min, hit_left ? hit.t : range.max}, hit);

					return hit_left || hit_right;
				}

				return false;
			}
		}

		return false;
	}
}