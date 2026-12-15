#pragma once

#include "range.hh"
#include "vec4.hh"

namespace pt
{
	struct aabb
	{
		static aabb merge(aabb const& a1, aabb const& a2);

		aabb() = default;
		aabb(range rx, range ry, range rz);
		aabb(vec4 min, vec4 max);

		vec4 center() const;
		vec4 min() const;
		vec4 max() const;

		float volume() const;

		range x;
		range y;
		range z;
	};
}