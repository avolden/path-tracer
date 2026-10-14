#pragma once

#include "vec4.hh"

namespace pt
{
	struct plane
	{
		vec4  n;
		vec4  o;
		float size;
	};
}