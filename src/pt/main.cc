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

struct RootArgs
{
	uint32_t crt_sample;
	uint32_t sample_count;
	uint32_t width;
	uint32_t height;
};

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

	FILE* f = fopen("output.ppm", "wb");
	if (!f)
		return 1;

	display disp;

	window win("main_window");
	win.set_size({1280, 720});
	gpu::Device* device =
		gpu::create_device(
			{.window = win.native_handle(), .swapchain_format = gpu::Format::bgra8_unorm})
			.device;
	if (!device)
		return 1;

	FILE* sh = fopen("res/shaders/screen_tex.spv", "rb");

	gpu::PSO* pso {nullptr};
	if (sh)
	{
		fseek(sh, 0, SEEK_END);
		uint32_t size = ftell(sh);
		fseek(sh, 0, SEEK_SET);
		uint8_t* buf = new uint8_t[size];
		fread(buf, 1, size, sh);

		pso = gpu::create_graphics_pso(
			device, {
						.vertex = {.code = {buf, size}, .entry_point = "v_main"},
						.fragment = {.code = {buf, size}, .entry_point = "f_main"},
						.color_targets = {{.format = gpu::Format::bgra8_unorm}}
        });

		delete[] buf;
	}

	if (!pso)
		return 1;

	gpu::TimelinePoint latest_completion {.semaphore = create_timeline_semaphore(device)};
	gpu::CommandPool*  command_pools[] = {create_command_pool(device),
	                                      create_command_pool(device)};

	uint32_t buf_size = width * height * 4 * sizeof(float);

	// TODO could be smaller than 1024 bytes, should align on 16 bytes
	gpu::GpuHeap                 data_heap = create_gpu_heap(device, 1024);
	gpu::BumpAllocator           data_allocator(data_heap.range);
	gpu::GpuCpuRange<byte> const frame_ranges[2] {
		data_allocator.allocate(sizeof(RootArgs)),
		data_allocator.allocate(sizeof(RootArgs))};

	gpu::UploadQueue            uploads(device, buf_size * 2);
	gpu::TextureDescriptorHeap* texture_descriptor_heap =
		create_texture_descriptor_heap(device, 1);
	gpu::TextureDescriptorHeap* compute_descriptor_heap =
		create_texture_descriptor_heap(device, 2);
	// TODO could be smaller than 3 times the texture size, should align size by device
	// caps -> texture heap alignment
	gpu::TextureHeap      texture_heap = create_texture_heap(device, buf_size * 4);
	gpu::TextureAllocator texture_allocator(device, texture_heap, 4);

	gpu::CommandBuffer* texture_commands = begin_commands(command_pools[0]);

	// Textures
	uint32_t compute_id {0};

	gpu::PlacedTexture textures_src[2];
	for (int i {0}; i < 2; ++i)
	{
		textures_src[i] = texture_allocator.allocate({
			.extent = {.x = width, .y = height, .z = 1},
			.format = gpu::Format::rgba32_float,
			.usage = gpu::TextureUsage::storage | gpu::TextureUsage::sampled |
		             gpu::TextureUsage::transfer_destination,
		});
		gpu::initialize_texture(texture_commands, textures_src[i].texture);
	}

	gpu::PlacedTexture textures_dst[2];
	for (int i {0}; i < 2; ++i)
	{
		textures_dst[i] = texture_allocator.allocate({
			.extent = {.x = width, .y = height, .z = 1},
			.format = gpu::Format::rgba8_unorm,
			.usage = gpu::TextureUsage::sampled | gpu::TextureUsage::storage,
		});
		gpu::initialize_texture(texture_commands, textures_src[i].texture);
	}

	gpu::write_texture_descriptor(texture_descriptor_heap, 0, textures_dst[0].texture,
	                              gpu::TextureDescriptorType::sampled);
	gpu::end_commands(texture_commands);
	latest_completion.value++;
	gpu::submit(device,
	            {.commands = {texture_commands}, .completion = latest_completion});
	uploads.upload_texture(textures_src[0].texture, {cam.buf, buf_size});
	uploads.wait();

	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui::GetIO().Fonts->AddFontDefaultVector();
	ImGui::GetIO().Fonts->AddFontDefaultBitmap();
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	ImGui_ImplWin32_Init(win.native_handle());

	nga_texture_id res_tex_id {texture_descriptor_heap, 0};

	sh = fopen("res/shaders/imgui.spv", "rb");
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
	ImGui_ImplNoGraphicsAPI_Init(device, imgui_shader, imgui_shader_size, "vMain",
	                             "fMain");
	delete[] imgui_shader;

	gpu::PSO* compute_pso {nullptr};
	sh = fopen("res/shaders/gamma_compute.spv", "rb");
	if (sh)
	{
		uint8_t* compute {nullptr};
		uint32_t compute_size {0};
		fseek(sh, 0, SEEK_END);
		compute_size = ftell(sh);
		fseek(sh, 0, SEEK_SET);
		compute = new uint8_t[compute_size];
		fread(compute, 1, compute_size, sh);

		compute_pso = gpu::create_compute_pso(
			device, {
						.code = {compute, compute_size},
                          .entry_point = "main"
        });
	}
	fclose(sh);

	uint32_t crt_sample {0};
	cam.render(f, world);
	bool running = true;
	while (running)
	{
		disp.update();
		if (win.closed())
		{
			running = false;
			break;
		}

		ImGui_ImplNoGraphicsAPI_NewFrame();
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

		if (latest_completion.value >= 2)
			gpu::wait_timeline({.semaphore = latest_completion.semaphore,
			                    .value = latest_completion.value});

		gpu::BumpAllocator frame_data(frame_ranges[latest_completion.value % 2]);
		gpu::CommandPool*  command_pool = command_pools[latest_completion.value % 2];
		gpu::reset_command_pool(command_pool);
		gpu::CommandBuffer*       commands = begin_commands(command_pool);
		gpu::SwapchainFrame const frame = acquire(commands);
		if (!frame.render_view)
			continue;

		if (crt_sample != cam.sample_count.load())
		{
			crt_sample = cam.sample_count.load();
			gpu::GpuCpuRange<RootArgs> const root = frame_data.allocate<RootArgs>();
			root.cpu->crt_sample = crt_sample;
			root.cpu->sample_count = cam.samples;
			root.cpu->width = width;
			root.cpu->height = height;
			uploads.upload_texture(textures_src[compute_id].texture, {cam.buf, buf_size});
			uploads.wait();

			gpu::write_texture_descriptor(compute_descriptor_heap, 0,
			                              textures_src[compute_id].texture,
			                              gpu::TextureDescriptorType::storage);
			gpu::write_texture_descriptor(compute_descriptor_heap, 1,
			                              textures_dst[compute_id].texture,
			                              gpu::TextureDescriptorType::storage);
			gpu::bind_pso(commands, compute_pso);
			gpu::set_texture_descriptor_heap(commands, compute_descriptor_heap);
			gpu::dispatch(commands, root.gpu, {(width + 7) / 8, (height + 7) / 8, 1});

			gpu::barrier(commands, gpu::Stage::compute, gpu::Access::shader_write,
			             gpu::Stage::fragment, gpu::Access::shader_read);

			gpu::write_texture_descriptor(texture_descriptor_heap, 0,
			                              textures_dst[compute_id].texture,
			                              gpu::TextureDescriptorType::sampled);
			compute_id = compute_id % 2;
		}

		gpu::begin_render_pass(commands, {
											 .colors = {{
												 .render_view = frame.render_view,
												 .load = gpu::LoadOp::clear,
											 }},
										 });

		ImGui::Begin("Properties");
		ImGui::ProgressBar(cam.sample_count.load() / (float)cam.samples);
		ImGui::End();

		ImGui::Begin("Viewer");
		static float size {1.f};
		ImGui::SliderFloat("Size", &size, 0.25f, 2.f);
		ImGui::Image((ImTextureID)&res_tex_id, ImVec2(width * size, height * size));
		ImGui::End();

		// ImGui::ShowDemoWindow();

		ImGui::Render();
		ImGui_ImplNoGraphicsAPI_RenderDrawData(ImGui::GetDrawData(), commands);
		gpu::end_render_pass(commands);
		gpu::end_commands(commands);
		latest_completion.value++;
		gpu::submit_and_present(
			device, {.commands = {commands}, .completion = latest_completion});
	}

	fclose(f);

	cam.stop_render();

	gpu::wait_idle(device);

	ImGui_ImplNoGraphicsAPI_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::Shutdown();

	gpu::destroy_pso(compute_pso);

	texture_allocator.free(textures_src[0]);
	texture_allocator.free(textures_src[1]);
	texture_allocator.free(textures_dst[0]);
	texture_allocator.free(textures_dst[1]);
	gpu::destroy_texture_heap(texture_heap);
	gpu::destroy_texture_descriptor_heap(compute_descriptor_heap);
	gpu::destroy_texture_descriptor_heap(texture_descriptor_heap);
	uploads.destroy();
	gpu::destroy_gpu_heap(data_heap);
	gpu::destroy_command_pool(command_pools[0]);
	gpu::destroy_command_pool(command_pools[1]);

	gpu::destroy_timeline_semaphore(latest_completion.semaphore);
	gpu::destroy_pso(pso);
	gpu::destroy_device(device);

	return 0;
}