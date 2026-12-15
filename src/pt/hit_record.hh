#pragma once

#include "math/vec4.hh"

namespace pt
{
	struct ray;
	struct material;

	struct hit_record
	{
		vec4      p;
		vec4      n;
		float     t {0.f};
		material* mat;
		bool      front_face {false};

		void set_normal(ray const& r, vec4 normal);
	};

}