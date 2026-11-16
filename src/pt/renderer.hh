#pragma once

#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <NoGraphicsAPIUtility/bump_allocator.hpp>
#include <NoGraphicsAPIUtility/texture_allocator.hpp>
#include <stdint.h>

#include <vector.hh>

namespace pt
{
	struct camera;

	struct RootArgs
	{
		float*   buffer_source;
		uint32_t crt_sample;
		uint32_t sample_count;
		uint32_t width;
		uint32_t height;
	};

	struct render_context
	{
		render_context(gpu::Device* d, gpu::PSO* pso, camera* c);
		~render_context();

		void update(gpu::CommandBuffer* cmd);

		uint32_t width, height;

		gpu::GpuHeap                data_heap;
		gpu::BumpAllocator          data_allocator;
		gpu::GpuCpuRange<gpu::byte> compute_data[2];
		uint32_t                    compute_id {0};
		gpu::PSO*                   compute_pso;

		gpu::TextureDescriptorHeap* texture_desc_heap;
		gpu::TextureDescriptorHeap* compute_desc_heap;
		gpu::TextureHeap            texture_heap;
		gpu::TextureAllocator       texture_allocator;
		gpu::PlacedTexture          textures[2];

		camera*  cam;
		uint32_t current_sample {0};
	};

	struct renderer
	{
		renderer(void* hwnd);
		~renderer();

		// TODO return ctx id
		render_context* init(camera* cam);
		void            destroy(render_context* ctx);

		void begin_render();
		void end_render();

		gpu::Device* device;

		gpu::TimelinePoint timeline;
		gpu::CommandPool*  pools[2];

		gpu::CommandBuffer* cmd;

		gpu::PSO* compute_pso;

		mc::vector<render_context*> ctxs;
	};
}