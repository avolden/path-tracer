#pragma once

#include <float.h>

namespace pt
{
	struct range
	{
		static range const none;
		static range const all;

		static range merge(range const& r1, range const& r2);

		float size() const;

		bool contains(float f) const;
		bool surrounds(float f) const;

		float clamp(float f) const;

		float min {FLT_MAX};
		float max {-FLT_MAX};
	};
}