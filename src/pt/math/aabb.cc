#include "aabb.hh"

namespace pt
{
	vec4 aabb::min() const
	{
		return o.sub3({ext_x, ext_y, ext_z});
	}

	vec4 aabb::max() const
	{
		return o.add3({ext_x, ext_y, ext_z});
	}
}