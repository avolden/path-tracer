#include "trig.hh"

#if PT_WINDOWS()
#define _USE_MATH_DEFINES
#endif
#include <math.h>

namespace pt
{
	float deg(float rad)
	{
		return rad * 180 * M_1_PI;
	}

	float rad(float deg)
	{
		return deg * M_PI / 180.0;
	}
}