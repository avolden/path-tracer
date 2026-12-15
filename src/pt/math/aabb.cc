#include "aabb.hh"

namespace pt
{
	aabb aabb::merge(aabb const& a1, aabb const& a2)
	{
		return {
			range::merge(a1.x, a2.x),
			range::merge(a1.y, a2.y),
			range::merge(a1.z, a2.z),
		};
	}

	aabb::aabb(range rx, range ry, range rz)
	: x {rx}
	, y {ry}
	, z {rz}
	{}

	aabb::aabb(vec4 min, vec4 max)
	: x {min.x, max.x}
	, y {min.y, max.y}
	, z {min.z, max.z}
	{}

	vec4 aabb::center() const
	{
		return {x.min + x.size() / 2.f, y.min + y.size() / 2.f, z.min + z.size() / 2.f,
		        0.f};
	}

	vec4 aabb::min() const
	{
		return {x.min, y.min, z.min, 0};
	}

	vec4 aabb::max() const
	{
		return {x.max, y.max, z.max, 0};
	}

	float aabb::volume() const
	{
		return x.size() * y.size() * z.size();
	}
}