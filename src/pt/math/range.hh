#pragma once

#include <float.h>

namespace pt
{
	struct range
	{
		static range const none;
		static range const all;

		float size() const;

		bool contains(float f) const;
		bool surrounds(float f) const;

		float clamp(float f) const;

		float min {FLT_MAX};
		float max {-FLT_MAX};
	};
}