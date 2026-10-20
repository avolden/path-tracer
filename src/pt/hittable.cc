#include "hittable.hh"

#include "math/range.hh"
#include "math/ray.hh"
#include "math/sphere.hh"

namespace pt
{
	void hit_record::set_normal(ray const& r, vec4 normal)
	{
		front_face = r.dir.dot3(normal) < 0;
		n = front_face ? normal : normal.neg3();
	}

	hittable::hittable(sphere const& s, material* mat)
	: s {s}
	, mat {mat}
	, t {type::sphere}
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
			default: break;
		}

		return false;
	}
}