#include <corecrt_math_defines.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "bvh_tree.hh"
#include "camera.hh"
#include "core/time.hh"
#include "hittable.hh"
#include "hittable_group.hh"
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

namespace
{
	struct fmt_time
	{
		uint8_t hours;
		uint8_t minutes;
		float   seconds;
	};

	fmt_time format_time(float s)
	{
		fmt_time res;
		res.hours = s / (60 * 60);
		res.minutes = (s - (res.hours * 3600)) / 60;
		res.seconds = s - (res.hours * 3600) - (res.minutes * 60);

		return res;
	}
}

int main([[maybe_unused]] int argc, [[maybe_unused]] char** argv)
{
	math::init_random();
	mc::vector<hittable> hittables;
	hittables.reserve(44 * 44 + 4);
	hittable_group world;

	material mat_ground {material::lambertian_params({0.5, 0.5, 0.5, 1.0})};
	hittables.emplace_back(sphere({0, -1000, -1}, 1000), &mat_ground);
	world.add(&hittables.back());

	mc::vector<material> materials;
	materials.reserve(44 * 44);
	for (int a = -22; a < 22; ++a)
	{
		for (int b = -22; b < 22; ++b)
		{
			float r = math::rand();
			vec4  center = {a + 0.9f * math::rand(), 0.2, b + 0.9f * math::rand(), 0};

			if (center.sub3({4, 0.2, 0}).len3() > 0.9)
			{
				if (r < 0.8)
				{
					vec4 col = math::vec_rand3(0, 1).mul3(math::vec_rand3(0, 1));
					materials.emplace_back(material::lambertian_params(col));
					hittables.emplace_back(sphere {center, 0.2},
					                       &materials[materials.size() - 1]);
				}
				else if (r < 0.95)
				{
					vec4  col = math::vec_rand3(0, 1);
					float fuzz = math::rand(0, .5);
					materials.emplace_back(material::metal_params(col, fuzz));
					hittables.emplace_back(sphere {center, 0.2},
					                       &materials[materials.size() - 1]);
				}
				else
				{
					materials.emplace_back(material::dielectric_params(1.5));
					hittables.emplace_back(sphere {center, 0.2},
					                       &materials[materials.size() - 1]);
				}
				world.add(&hittables.back());
			}
		}
	}

	material mat_1 {material::dielectric_params(1.5)};
	hittables.emplace_back(sphere({0, 1, 0, 0}, 1.0), &mat_1);
	world.add(&hittables.back());
	material mat_2 {material::lambertian_params({0.4, 0.2, 0.1, 1})};
	hittables.emplace_back(sphere({-4, 1, 0, 0}, 1.0), &mat_2);
	world.add(&hittables.back());
	material mat_3 {material::metal_params({0.7, 0.6, 0.4, 1}, 0)};
	hittables.emplace_back(sphere({4, 1, 0, 0}, 1.0), &mat_3);
	world.add(&hittables.back());

	hittable world_bvh {bvh_node(world)};
	bvh_tree world_bvh2;
	world_bvh2.build(world.children);

	camera cam;
	camera preview;
	preview.preview = true;
	camera::desc desc;
	preview.init(desc);
	preview.render(world_bvh2, world.children);

	display disp;

	window win("main_window");
	win.set_size({1280, 720});

	renderer        rd(win.native_handle());
	render_context* preview_ctx = rd.init(&preview);

	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui::GetIO().Fonts->AddFontDefaultVector();
	ImGui::GetIO().Fonts->AddFontDefaultBitmap();
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	ImGui_ImplWin32_Init(win.native_handle());

	nga_texture_id prv_tex_id {preview_ctx->texture_desc_heap, 0};
	nga_texture_id res_tex_id {nullptr, 0};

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

	render_context* cam_ctx {nullptr};
	static auto render_preview = [&rd, &preview, &preview_ctx, &prv_tex_id, &world_bvh2,
	                              &world](camera::desc& desc, bool init_ctx)
	{
		preview.stop_render();
		preview.init(desc);
		if (init_ctx)
		{
			rd.destroy(preview_ctx);
			preview_ctx = rd.init(&preview);
		}
		preview.render(world_bvh2, world.children);
		prv_tex_id.descriptor_heap = preview_ctx->texture_desc_heap;
	};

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
			ImGui::DockBuilderDockWindow("Preview",
			                             ImGui::DockBuilderGetCentralNode(center)->ID);
			ImGui::DockBuilderFinish(dockspace);
			first_frame = false;
		}

		ImGui::Begin("Properties");
		ImGui::SeparatorText("Quality");
		ImGui::BeginDisabled(!cam.processes.empty());
		uint32_t res[2] {desc.width, desc.height};
		if (ImGui::InputScalarN("Resolution", ImGuiDataType_U32, &res, 2, nullptr,
		                        nullptr, nullptr))
		{
			desc.width = res[0];
			if (desc.width == 0)
				desc.width = 100;
			desc.height = res[1];
			if (desc.height == 0)
				desc.height = 100;

			render_preview(desc, true);
		}
		if (ImGui::InputScalar("Samples", ImGuiDataType_U32, &desc.samples))
		{
			if (desc.samples == 0)
				desc.samples = 1;
		}

		ImGui::SeparatorText("Camera");
		if (ImGui::InputScalarN("Look At", ImGuiDataType_Float, &desc.look_at, 3))
			render_preview(desc, false);
		if (ImGui::InputScalarN("Center", ImGuiDataType_Float, &desc.center, 3))
			render_preview(desc, false);
		if (ImGui::InputFloat("FOV", &desc.fov))
			render_preview(desc, false);

		ImGui::SeparatorText("Blur");
		if (ImGui::InputFloat("Defocus Angle", &desc.defocus_angle))
			render_preview(desc, false);
		if (ImGui::InputFloat("Focus Distance", &desc.focus_dist))
			render_preview(desc, false);

		ImGui::Separator();
		if (ImGui::Button("Render"))
		{
			cam.init(desc);
			rd.destroy(cam_ctx);
			cam_ctx = rd.init(&cam);
			cam.render(world_bvh2, world.children);
			res_tex_id.descriptor_heap = cam_ctx->texture_desc_heap;
		}
		ImGui::EndDisabled();

		ImGui::SameLine();
		ImGui::BeginDisabled(cam.pixel_count.load() ==
		                     cam.d.width * cam.d.height * cam.d.samples);
		if (ImGui::Button("Stop"))
			cam.stop_render();
		ImGui::EndDisabled();

		ImGui::SameLine();
		ImGui::BeginDisabled(cam.pixel_count.load() !=
		                     cam.d.width * cam.d.height * cam.d.samples);
		if (ImGui::Button("Save"))
			cam.save_to_file("output.png");
		ImGui::EndDisabled();

		ImGui::ProgressBar(cam.pixel_count.load() /
		                   (float)(cam.d.width * cam.d.height * cam.d.samples));
		fmt_time t = format_time(cam.total_time.load());
		ImGui::Text("Total time: %02u:%02u:%06.3f", t.hours, t.minutes, t.seconds);
		t = format_time(time::elapsed_sec(cam.render_start, cam.render_end.load()));
		ImGui::Text("Real time: %02u:%02u:%06.3f", t.hours, t.minutes, t.seconds);

		ImGui::SeparatorText("Preview Render");
		ImGui::ProgressBar(
			preview.pixel_count.load() /
			(float)(preview.d.width * preview.d.height * preview.d.samples));
		t = format_time(preview.total_time.load());
		ImGui::Text("Total time: %02u:%02u:%06.3f", t.hours, t.minutes, t.seconds);
		t = format_time(
			time::elapsed_sec(preview.render_start, preview.render_end.load()));
		ImGui::Text("Real time: %02u:%02u:%06.3f", t.hours, t.minutes, t.seconds);

		ImGui::End();

		static float size {1.f};
		ImGui::Begin("Viewer", nullptr, ImGuiWindowFlags_HorizontalScrollbar);
		{
			ImGui::SliderFloat("Size", &size, 0.25f, 2.f);
			ImVec2 rect(cam.d.width * size, cam.d.height * size);
			if (res_tex_id.descriptor_heap != nullptr)
				ImGui::Image((ImTextureID)&res_tex_id, rect);
			else
				ImGui::Dummy(rect);
		}
		ImGui::End();

		ImGui::Begin("Preview", nullptr, ImGuiWindowFlags_HorizontalScrollbar);
		{
			ImGui::SliderFloat("Size", &size, 0.25f, 2.f);
			ImVec2 rect(preview.d.width * size, preview.d.height * size);
			if (prv_tex_id.descriptor_heap != nullptr)
				ImGui::Image((ImTextureID)&prv_tex_id, rect);
			else
				ImGui::Dummy(rect);
		}
		ImGui::End();

		// ImGui::ShowDemoWindow();

		rd.begin_render();
		rd.end_render();
	}

	preview.stop_render();
	cam.stop_render();

	gpu::wait_idle(rd.device);
	ImGui_ImplNoGraphicsAPI_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::Shutdown();

	return 0;
}