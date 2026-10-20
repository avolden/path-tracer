#include "math.hh"

#include "vec4.hh"

#if PT_WINDOWS()
#define _USE_MATH_DEFINES
#endif
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

// #include <random>

namespace pt::math
{
	void init_random()
	{
		srand(time(nullptr));
	}

	float rand()
	{
		// static std::uniform_real_distribution<double> distribution(0.0, 1.0);
		// static std::mt19937                           generator;
		// return distribution(generator);
		return ::rand() / (static_cast<double>(RAND_MAX) + 1.0);
	}

	float rand(float min, float max)
	{
		return min + (max - min) * rand();
	}

	vec4 vec_rand3(float min, float max, float w)
	{
		return {(float)math::rand(min, max), (float)math::rand(min, max),
		        (float)math::rand(min, max), w};
	}

	vec4 vec_rand(float min, float max)
	{
		return {(float)math::rand(min, max), (float)math::rand(min, max),
		        (float)math::rand(min, max), (float)math::rand(min, max)};
	}

	vec4 vec_rand_unit()
	{
		while (true)
		{
			vec4  v = vec_rand3(-1, 1, 0);
			float sq_len = v.sq_len();
			if (sq_len > FLT_EPSILON && sq_len <= 1)
			{
				v.w = 1;
				return v.div3(sqrtf(sq_len));
			}
		}
	}

	vec4 vec_rand_disk()
	{
		while (true)
		{
			vec4  v = {rand(-1, 1), rand(-1, 1), 0, 0};
			float sq_len = v.sq_len();
			if (sq_len < 1)
			{
				v.w = 1;
				return v;
			}
		}
	}

	vec4 vec_rand_hemisphere(vec4 const& n)
	{
		vec4 v = vec_rand_unit();
		if (v.dot3(n) > 0)
			return v;
		else
			return v.neg3();
	}

	vec4 generate_sphere_point()
	{
		float hor = ((rand()) * M_PI * 2);
		float ver = (asin(rand()) * 2 - 1) * M_PI;

		return {
			static_cast<float>(sin(hor) * cos(ver)),
			static_cast<float>(sin(hor) * sin(ver)),
			static_cast<float>(cos(hor)),
			1.f,
		};
	}
}