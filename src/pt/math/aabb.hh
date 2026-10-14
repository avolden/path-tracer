#pragma once

#include "vec4.hh"

namespace pt
{
	struct aabb
	{
		vec4 o;

		float ext_x {1.f};
		float ext_y {1.f};
		float ext_z {1.f};

		vec4 min() const;
		vec4 max() const;
	};
}