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

#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <NoGraphicsAPIUtility/bump_allocator.hpp>
// #include <NoGraphicsAPIUtility/math.hpp>
#include "renderer.hh"
#include <NoGraphicsAPIUtility/texture_allocator.hpp>
#include <NoGraphicsAPIUtility/upload_queue.hpp>

#include "imgui/imgui_impl_nga.hh"
#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#include <imgui_impl_win32.h>

#include <win/display.hh>
#include <win/window.hh>

#if PT_WINDOWS()
#include <win32/misc.h>
#include <win32/shell.h>
#include <win32/threads.h>
#endif

using namespace pt;

int main(int argc, char** argv)

{
	constexpr uint32_t width = 640;
	constexpr uint32_t height = 480;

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

	camera cam(width, height);

	display disp;

	window win("main_window");
	win.set_size({1280, 720});

	renderer rd(win.native_handle());
	rd.init(width, height, &cam);

	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui::GetIO().Fonts->AddFontDefaultVector();
	ImGui::GetIO().Fonts->AddFontDefaultBitmap();
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	ImGui_ImplWin32_Init(win.native_handle());

	nga_texture_id res_tex_id {rd.ctx->texture_desc_heap, 0};

	FILE*    sh = fopen("res/shaders/imgui.spv", "rb");
	uint8_t* imgui_shader {nullptr};
	uint32_t imgui_shader_size {0};
	if (sh)
	{
		fseek(sh, 0, SEEK_END);
		imgui_shader_size = ftell(sh);
		fseek(sh, 0, SEEK_SET);
		imgui_shader = new uint8_t[imgui_shader_size];
		fread(imgui_shader, 1, imgui_shader_size, sh);
	}
	fclose(sh);
	ImGui_ImplNoGraphicsAPI_Init(rd.device, imgui_shader, imgui_shader_size, "vMain",
	                             "fMain");
	delete[] imgui_shader;

	cam.render(world);
	bool running = true;
	while (running)
	{
		disp.update();
		if (win.closed())
		{
			running = false;
			break;
		}
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		ImGuiID     dockspace = ImGui::DockSpaceOverViewport();
		static bool first_frame {true};
		if (first_frame)
		{
			ImGuiID center;
			ImGuiID left = ImGui::DockBuilderSplitNode(dockspace, ImGuiDir_Left, 0.33,
			                                           nullptr, &center);
			ImGui::DockBuilderDockWindow("Properties", left);
			ImGui::DockBuilderDockWindow("Viewer",
			                             ImGui::DockBuilderGetCentralNode(center)->ID);
			ImGui::DockBuilderFinish(dockspace);
			first_frame = false;
		}

		rd.begin_render();

		ImGui::Begin("Properties");
		ImGui::ProgressBar(cam.sample_count.load() / (float)cam.samples);
		ImGui::End();

		ImGui::Begin("Viewer", nullptr, ImGuiWindowFlags_HorizontalScrollbar);
		static float size {1.f};
		ImGui::SliderFloat("Size", &size, 0.25f, 2.f);
		ImGui::Image((ImTextureID)&res_tex_id, ImVec2(width * size, height * size));
		ImGui::End();

		// ImGui::ShowDemoWindow();

		rd.end_render();
	}

	cam.stop_render();

	gpu::wait_idle(rd.device);
	ImGui_ImplNoGraphicsAPI_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::Shutdown();

	return 0;
}