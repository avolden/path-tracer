#include "renderer.hh"

#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <stdint.h>
#include <stdio.h>

#include "camera.hh"
#include "log.hh"

#include "imgui/imgui_impl_nga.hh"
#include <imgui/imgui.h>

namespace pt
{

	render_context::render_context(gpu::Device* d, gpu::PSO* pso, camera* c)
	: width {c->d.width}
	, height {c->d.height}
	, data_heap {gpu::create_gpu_heap(d, (512 + width * height * 4 * sizeof(float)) * 2)}
	, data_allocator {data_heap.range}
	, compute_pso {pso}
	, texture_desc_heap {gpu::create_texture_descriptor_heap(d, 1)}
	, compute_desc_heap {gpu::create_texture_descriptor_heap(d, 1)}
	// TODO need to align texture size with device caps texture alignment
	, texture_heap {gpu::create_texture_heap(d, width * height * 4 * 3)}
	, texture_allocator {d, texture_heap, 4}
	, cam {c}
	{
		compute_data[0] =
			data_allocator.allocate(512 + width * height * 4 * sizeof(float));
		compute_data[1] =
			data_allocator.allocate(512 + width * height * 4 * sizeof(float));

		gpu::CommandPool*   pool = gpu::create_command_pool(d);
		gpu::TimelinePoint  timeline {.semaphore = gpu::create_timeline_semaphore(d)};
		gpu::CommandBuffer* cmd = gpu::begin_commands(pool);

		for (uint32_t i {0}; i < 2; ++i)
		{
			textures[i] = texture_allocator.allocate({
				.extent = {.x = width, .y = height, .z = 1},
				.format = gpu::Format::rgba8_unorm,
				.usage = gpu::TextureUsage::sampled | gpu::TextureUsage::storage
            });
			gpu::initialize_texture(cmd, textures[i].texture);
		}

		gpu::end_commands(cmd);
		++timeline.value;
		gpu::submit(d, {.commands = {cmd}, .completion = timeline});
		gpu::wait_timeline(timeline);
		gpu::destroy_timeline_semaphore(timeline.semaphore);
		gpu::destroy_command_pool(pool);
	}

	render_context::~render_context()
	{
		texture_allocator.free(textures[0]);
		texture_allocator.free(textures[1]);
		gpu::destroy_texture_heap(texture_heap);
		gpu::destroy_texture_descriptor_heap(compute_desc_heap);
		gpu::destroy_texture_descriptor_heap(texture_desc_heap);
		gpu::destroy_gpu_heap(data_heap);
	}

	void render_context::update(gpu::CommandBuffer* cmd)
	{
		gpu::BumpAllocator compute_alloc {compute_data[compute_id]};

		if (current_sample != cam->sample_count.load())
		{
			current_sample = cam->sample_count.load();
			gpu::GpuCpuRange<RootArgs> root = compute_alloc.allocate<RootArgs>();
			gpu::GpuCpuRange<float>    texture_src =
				compute_alloc.allocate<float>(width * height * 4);
			memcpy(texture_src.cpu, cam->buf, width * height * 4 * sizeof(float));
			root.cpu->buffer_source = texture_src.gpu;
			root.cpu->crt_sample = current_sample;
			root.cpu->sample_count = cam->d.samples;
			root.cpu->width = width;
			root.cpu->height = height;

			gpu::write_texture_descriptor(compute_desc_heap, 0,
			                              textures[compute_id].texture,
			                              gpu::TextureDescriptorType::storage);
			gpu::bind_pso(cmd, compute_pso);
			gpu::set_texture_descriptor_heap(cmd, compute_desc_heap);
			gpu::dispatch(cmd, root.gpu, {(width + 7) / 8, (height + 7) / 8, 1});

			gpu::barrier(cmd, gpu::Stage::compute, gpu::Access::shader_write,
			             gpu::Stage::fragment, gpu::Access::shader_read);

			gpu::write_texture_descriptor(texture_desc_heap, 0,
			                              textures[compute_id].texture,
			                              gpu::TextureDescriptorType::sampled);
			compute_id = (compute_id + 1) % 2;
		}
	}

	renderer::renderer(void* hwnd)
	: device {gpu::create_device({hwnd, gpu::Format::bgra8_unorm}).device}
	, timeline {.semaphore = gpu::create_timeline_semaphore(device)}
	, pools {gpu::create_command_pool(device), gpu::create_command_pool(device)}
	{
		FILE* f = fopen("res/shaders/gamma_compute.spv", "rb");
		log::ensure(f != nullptr, "unable to open 'res/shaders/gamma_compute.spv'");
		uint8_t* compute {nullptr};
		uint32_t compute_size {0};

		fseek(f, 0, SEEK_END);
		compute_size = ftell(f);
		fseek(f, 0, SEEK_SET);

		compute = new uint8_t[compute_size];
		fread(compute, 1, compute_size, f);

		// TODO set correct threadgroup for macos
		compute_pso = gpu::create_compute_pso(
			device, {
						.code = {compute, compute_size},
                          .entry_point = "main"
        });

		fclose(f);
	}

	renderer::~renderer()
	{
		gpu::wait_idle(device);

		for (uint32_t i {0}; i < ctxs.size(); ++i)
			delete ctxs[i];

		gpu::destroy_command_pool(pools[0]);
		gpu::destroy_command_pool(pools[1]);
		gpu::destroy_timeline_semaphore(timeline.semaphore);
		gpu::destroy_pso(compute_pso);
		gpu::destroy_device(device);
	}

	render_context* renderer::init(camera* cam)
	{
		ctxs.emplace_back(new render_context(device, compute_pso, cam));
		return ctxs.back();
	}

	void renderer::destroy(render_context* ctx)
	{
		for (uint32_t i {0}; i < ctxs.size(); ++i)
		{
			if (ctxs[i] == ctx)
			{
				gpu::wait_idle(device);
				ctxs.swap_pop_back(i);
				delete ctx;
			}
		}
	}

	void renderer::begin_render()
	{
		if (timeline.value >= 2)
			gpu::wait_timeline(timeline);

		ImGui_ImplNoGraphicsAPI_NewFrame();

		gpu::CommandPool* pool = pools[timeline.value % 2];
		gpu::reset_command_pool(pool);
		cmd = gpu::begin_commands(pool);

		for (uint32_t i {0}; i < ctxs.size(); ++i)
			ctxs[i]->update(cmd);

		gpu::SwapchainFrame frame = gpu::acquire(cmd);

		gpu::begin_render_pass(cmd, {
										.colors = {{
											.render_view = frame.render_view,
											.load = gpu::LoadOp::clear,
										}},
									});
	}

	void renderer::end_render()
	{
		ImGui::Render();
		ImGui_ImplNoGraphicsAPI_RenderDrawData(ImGui::GetDrawData(), cmd);

		gpu::end_render_pass(cmd);
		gpu::end_commands(cmd);
		++timeline.value;
		gpu::submit_and_present(device, {.commands = {cmd}, .completion = timeline});
	}
}