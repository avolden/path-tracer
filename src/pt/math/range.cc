#include "range.hh"

#include <float.h>

namespace pt
{
	range const range::none {FLT_MAX, -FLT_MAX};
	range const range::all {-FLT_MAX, FLT_MAX};

	float range::size() const
	{
		return max - min;
	}

	bool range::contains(float f) const
	{
		return f >= min && f <= max;
	}

	bool range::surrounds(float f) const
	{
		return f > min && f < max;
	}

	float range::clamp(float f) const
	{
		if (f < min)
			return min;
		if (f > max)
			return max;

		return f;
	}

}