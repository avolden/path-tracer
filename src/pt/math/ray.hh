#pragma once

#include "vec4.hh"

namespace pt
{
	struct plane;
	struct aabb;
	struct sphere;
	struct range;

	struct ray
	{
		vec4 o;
		vec4 dir;
		// float dist;

		vec4 at(float t) const;

		float intersects(sphere const& s, range const& r) const;

		float intersects(aabb const& a, range const& r) const;
		// TODO
		// float intersects(plane const& p) const;
	};
}