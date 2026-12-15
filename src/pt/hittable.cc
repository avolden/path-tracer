#include "hittable.hh"

#include "bvh_node.hh"
#include "hit_record.hh"
#include "math/aabb.hh"
#include "math/range.hh"
#include "math/ray.hh"
#include "math/sphere.hh"

namespace pt
{
	hittable::hittable(sphere const& s, material* mat)
	: mat {mat}
	, s {s}
	, t {type::sphere}
	{}

	hittable::hittable(bvh_node const& node)
	: mat {nullptr}
	, bvh {node}
	, t {type::bvh}
	{}

	bool hittable::hit(ray const& r, range const& range, hit_record& hit) const
	{
		switch (t)
		{
			case type::sphere:
			{
				float t = r.intersects(s, range);
				if (t >= 0)
				{
					hit.t = t;
					hit.p = r.at(t);
					hit.set_normal(r, hit.p.sub3(s.o).div3(s.r));
					hit.mat = mat;
					return true;
				}
				break;
			}

			case type::bvh:
			{
				if (r.intersects(bvh.bbox, range))
				{
					bool hit_left = bvh.left->hit(r, range, hit);
					bool hit_right =
						bvh.right->hit(r, {range.min, hit_left ? hit.t : range.max}, hit);

					return hit_left || hit_right;
				}
				break;
			}
			default: break;
		}

		return false;
	}

	aabb hittable::bounding_box() const
	{
		switch (t)
		{
			case type::sphere: return {s.o.sub3(s.r), s.o.add3(s.r)};
			case type::bvh: return bvh.bbox;
		}

		return {};
	}
}