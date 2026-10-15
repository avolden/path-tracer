#include <float.h>
#include <stdint.h>
#include <stdio.h>

#include "camera.hh"
#include "hittable.hh"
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

	camera cam(1280, 720);

	mc::vector<hittable> world;
	world.emplace_back(sphere({0, 0, -1}, 0.5));
	world.emplace_back(sphere({0, -100.5, -1}, 100));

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