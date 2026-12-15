#pragma once

#include "core/mem/bump_alloc.hh"
#include "math/aabb.hh"

#include <array_view.hh>

#include <stdint.h>

namespace pt
{
	struct hittable;

	struct ray;
	struct range;
	struct hit_record;

	struct bvh_tree
	{
		struct node
		{
			enum class type
			{
				leaf,
				branch
			};

			node();

			union
			{
				struct
				{
					aabb  bbox;
					node* left;
					node* right;
				} branch;

				struct
				{
					uint32_t id;
				} leaf;
			};

			type t;
		};

		bvh_tree();

		void  build(mc::array_view<hittable*> arr);
		node* build_node(mc::array_view<hittable*> arr, mc::mut_array_view<uint32_t> ids);

		bool hit(mc::array_view<hittable*> arr, ray const& r, range const& range,
		         hit_record& hit) const;
		bool hit_node(node* n, mc::array_view<hittable*> arr, ray const& r,
		              range const& range, hit_record& hit) const;

		node* root;

		bump_alloc alloc;
	};
}