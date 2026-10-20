#include <corecrt_math_defines.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "camera.hh"
#include "hittable.hh"
#include "material.hh"
#include "math/math.hh"
#include "math/sphere.hh"

#include <vector.hh>

#if PT_WINDOWS()
#include <win32/shell.h>
#include <win32/threads.h>
#endif

using namespace pt;

int main(int argc, char** argv)
{
	math::init_random();
	mc::vector<hittable> world;

	material mat_ground {material::lambertian_params({0.5, 0.5, 0.5, 1.0})};
	world.emplace_back(sphere({0, -1000, -1}, 1000), &mat_ground);

	mc::vector<material> materials;
	materials.reserve(22 * 22);
	for (int a = -11; a < 11; ++a)
	{
		for (int b = -11; b < 11; ++b)
		{
			float r = math::rand();
			vec4  center = {a + 0.9f * math::rand(), 0.2, b + 0.9f * math::rand(), 0};

			if (center.sub3({4, 0.2, 0}).len3() > 0.9)
			{
				if (r < 0.8)
				{
					vec4 col = math::vec_rand3(0, 1).mul3(math::vec_rand3(0, 1));
					materials.emplace_back(material::lambertian_params(col));
					world.emplace_back(sphere {center, 0.2},
					                   &materials[materials.size() - 1]);
				}
				else if (r < 0.95)
				{
					vec4  col = math::vec_rand3(0, 1);
					float fuzz = math::rand(0, .5);
					materials.emplace_back(material::metal_params(col, fuzz));
					world.emplace_back(sphere {center, 0.2},
					                   &materials[materials.size() - 1]);
				}
				else
				{
					materials.emplace_back(material::dielectric_params(1.5));
					world.emplace_back(sphere {center, 0.2},
					                   &materials[materials.size() - 1]);
				}
			}
		}
	}

	material mat_1 {material::dielectric_params(1.5)};
	world.emplace_back(sphere({0, 1, 0, 0}, 1.0), &mat_1);
	material mat_2 {material::lambertian_params({0.4, 0.2, 0.1, 1})};
	world.emplace_back(sphere({-4, 1, 0, 0}, 1.0), &mat_2);
	material mat_3 {material::metal_params({0.7, 0.6, 0.4, 1}, 0)};
	world.emplace_back(sphere({4, 1, 0, 0}, 1.0), &mat_3);

	camera cam(1280, 720);

	FILE* f = fopen("output.ppm", "wb");
	if (f)
	{
		cam.render(f, world);
		fclose(f);

#if PT_WINDOWS()
		HINSTANCE h = ShellExecuteA(nullptr, "open", "output.ppm", nullptr, nullptr, 5);
		WaitForSingleObject(h, INFINITE);
#endif
	}

	return 0;
}