#include "hit_record.hh"

#include "math/ray.hh"
#include "math/vec4.hh"

namespace pt
{
	void hit_record::set_normal(ray const& r, vec4 normal)
	{
		front_face = r.dir.dot3(normal) < 0;
		n = front_face ? normal : normal.neg3();
	}
}