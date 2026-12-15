#include "hittable_group.hh"
#include "hit_record.hh"
#include "hittable.hh"

#include <stdint.h>

namespace pt
{
	void hittable_group::add(hittable* h)
	{
		children.emplace_back(h);
		bbox = aabb::merge(bbox, h->bounding_box());
	}

	bool hittable_group::hit(ray const& r, range const& range, hit_record& hit) const
	{
		float closest = range.max;
		bool  hit_done {false};
		{
			for (uint32_t i {0}; i < children.size(); ++i)
			{
				if (children[i]->hit(r, {range.min, closest}, hit))
				{
					hit_done = true;
					closest = hit.t;
				}
			}
		}

		return hit_done;
	}
}