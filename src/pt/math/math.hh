#pragma once

namespace pt
{
	struct vec4;
}

// TODO this will need to be correctly splitted later to prevent a mess
namespace pt::math
{
	void  init_random();
	float rand();
	float rand(float min, float max);

	vec4 vec_rand3(float min, float max, float w = 1.f);
	vec4 vec_rand(float min, float max);
	vec4 vec_rand_unit();
	vec4 vec_rand_disk();
	vec4 vec_rand_hemisphere(vec4 const& n);

	vec4 generate_sphere_point();
}