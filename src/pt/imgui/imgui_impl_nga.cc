#include "imgui_impl_nga.hh"
#include <imgui.h>
#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <NoGraphicsAPI/types.h>
#include <NoGraphicsAPIUtility/bump_allocator.hpp>
#include <NoGraphicsAPIUtility/texture_allocator.hpp>
#include <NoGraphicsAPIUtility/upload_queue.hpp>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "math/mat4.hh"
#include "math/vec4.hh"

namespace
{
	struct NoGraphicsAPI_ctx
	{
		gpu::Device*                device;
		gpu::PSO*                   pso;
		gpu::SamplerDescriptorHeap* sampler_heap;

		gpu::GpuHeap       data_heap;
		gpu::BumpAllocator data_allocator;

		gpu::GpuCpuRange<byte> frame_ranges[2];
		uint32_t               frame_idx {0};

		// Use an upload queue to simplify texture creation/updates.
		// TODO Should implement the upload without it, since it forces a cpu wait.
		gpu::CommandPool*   pool;
		gpu::CommandBuffer* tex_cmd;
		gpu::TimelinePoint  timeline;
		gpu::GpuHeap        transfer_heap;
		gpu::BumpAllocator  transfer_allocator;
		// TODO use a vector of texture descriptor heap + heap, to handle potentially
		// large number of textures (does it ever happens ?)
		gpu::TextureDescriptorHeap*  texture_desc_heap[2];
		gpu::TextureHeap             texture_heap;
		gpu::TextureAllocator        texture_allocator;
		uint32_t                     last_tex_id {0};
		ImVector<gpu::PlacedTexture> textures;

		NoGraphicsAPI_ctx(gpu::Device* d)
		: device {d}
		, data_heap {gpu::create_gpu_heap(device, 1024 * 1024)}
		, data_allocator(data_heap.range)
		, pool {gpu::create_command_pool(device)}
		, tex_cmd {nullptr}
		, timeline {.semaphore = gpu::create_timeline_semaphore(device)}
		, transfer_heap {gpu::create_gpu_heap(device, 64 * 1024 * 1024)}
		, transfer_allocator {transfer_heap.range}
		, texture_heap {gpu::create_texture_heap(device, 64 * 1024 * 1024)}
		, texture_allocator(device, texture_heap, 1000)
		{}
	};

	struct vtx
	{
		float    pos[2];
		float    uv[2];
		uint32_t col;
	};

	struct root_args
	{
		vtx*     vertices;
		uint32_t padding0[2];
		float    proj[16];
		int32_t  tex_id;
	};

	void ortho_proj(float mtx[16], float l, float r, float t, float b)
	{
		memset(mtx, 0, 16 * sizeof(float));
		mtx[0] = 2.f / (r - l);
		mtx[5] = 2.f / (t - b);
		mtx[10] = -1.f;
		mtx[12] = (l + r) / (l - r);
		mtx[13] = (b + t) / (b - t);
		mtx[14] = 0;
		mtx[15] = 1.f;
	}

	void update_rect(NoGraphicsAPI_ctx* bd, ImTextureData* tex, uint32_t x, uint32_t y,
	                 uint32_t w, uint32_t h)
	{
		int32_t tex_idx = (int)(size_t)tex->BackendUserData;

		void const*                 src = tex->GetPixelsAt(x, y);
		gpu::GpuCpuRange<gpu::byte> transfer =
			bd->transfer_allocator.allocate(tex->GetPitch() * h);

		for (uint32_t r = 0; r < h; ++r)
			memcpy(transfer.cpu + (size_t)r * tex->GetPitch(), tex->GetPixelsAt(x, y + r),
			       tex->GetPitch());
		gpu::copy_memory_to_texture(bd->tex_cmd, gpu::gpu_range(transfer),
		                            bd->textures[tex_idx].texture,
		                            {
										.offset = {x, y, 0},
										.extent = {w, h, 1},
										.row_pitch_bytes = (uint64_t)tex->GetPitch(),
        });
	}
}

void ImGui_ImplNoGraphicsAPI_Init(gpu::Device* device, unsigned char const* shader_bytes,
                                  uint32_t shader_size, char const* vert_entry,
                                  char const* frag_entry)
{
	NoGraphicsAPI_ctx* bd = new NoGraphicsAPI_ctx(device);

	ImGuiIO& io = ImGui::GetIO();
	io.BackendRendererName = "imgui_impl_NoGraphicsAPI";
	io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
	io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
	io.BackendRendererUserData = bd;

	gpu::ColorTargetDesc color_target;
	color_target.format = gpu::Format::bgra8_unorm;
	color_target.blend.enabled = true;
	color_target.blend.color.source = gpu::BlendFactor::source_alpha;
	color_target.blend.color.destination = gpu::BlendFactor::one_minus_source_alpha;
	color_target.blend.color.operation = gpu::BlendOp::add;

	color_target.blend.alpha.source = gpu::BlendFactor::one;
	color_target.blend.alpha.destination = gpu::BlendFactor::one_minus_source_alpha;
	color_target.blend.alpha.operation = gpu::BlendOp::add;

	bd->pso = gpu::create_graphics_pso(
		device,
		{
			.vertex = {.code = {shader_bytes, shader_size}, .entry_point = vert_entry},
			.fragment = {.code = {shader_bytes, shader_size}, .entry_point = frag_entry},
			.color_targets = {color_target}
    });

	bd->sampler_heap = gpu::create_sampler_descriptor_heap(device, 1);
	gpu::write_sampler_descriptor(bd->sampler_heap, 0,
	                              {
									  .min_filter = gpu::Filter::linear,
									  .mag_filter = gpu::Filter::linear,
									  .address_u = gpu::AddressMode::clamp_to_edge,
									  .address_v = gpu::AddressMode::clamp_to_edge,
									  .address_w = gpu::AddressMode::clamp_to_edge,
								  });

	// TODO Correct size
	// TODO handle correct image count
	bd->frame_ranges[0] = bd->data_allocator.allocate(1024 * 1024 / 2);
	bd->frame_ranges[1] = bd->data_allocator.allocate(1024 * 1024 / 2);

	bd->texture_desc_heap[0] = gpu::create_texture_descriptor_heap(device, 1000);
	bd->texture_desc_heap[1] = gpu::create_texture_descriptor_heap(device, 1000);
}

void ImGui_ImplNoGraphicsAPI_Shutdown() {}

void ImGui_ImplNoGraphicsAPI_NewFrame() {}

void ImGui_ImplNoGraphicsAPI_RenderDrawData(ImDrawData*         draw_data,
                                            gpu::CommandBuffer* cmd)
{
	NoGraphicsAPI_ctx* bd = (NoGraphicsAPI_ctx*)ImGui::GetIO().BackendRendererUserData;
	bd->frame_idx = (bd->frame_idx + 1) % 2;
	gpu::BumpAllocator alloc(bd->frame_ranges[bd->frame_idx]);

	// TODO: Update textures.
	// - Most of the times, the list will have 1 element with an OK status, aka
	// nothing to do.
	// - This almost always points to ImGui::GetPlatformIO().Textures[] but is part of
	// ImDrawData to allow overriding or disabling texture updates.
	if (draw_data->Textures != nullptr)
		for (ImTextureData* tex : *draw_data->Textures)
			if (tex->Status != ImTextureStatus_OK)
				ImGui_ImplNoGraphicsAPI_UpdateTexture(tex);

	if (bd->tex_cmd)
	{
		gpu::end_commands(bd->tex_cmd);
		bd->timeline.value++;
		gpu::submit(bd->device,
		            {.commands = {bd->tex_cmd}, .completion = {bd->timeline}});

		gpu::wait_timeline(bd->timeline);
		bd->transfer_allocator.reset();
		bd->tex_cmd = nullptr;
	}

	// TODO: Setup render state:
	// - Alpha-blending enabled
	// - No backface culling
	// - No depth testing, no depth writing
	// - Scissor enabled
	gpu::set_depth_stencil(cmd, {.depth_test = false, .depth_write = false});

	// Setup texture sampler to bilinear (NOT point/nearest filtering).
	gpu::set_sampler_descriptor_heap(cmd, bd->sampler_heap);
	gpu::set_texture_descriptor_heap(cmd, bd->texture_desc_heap[0]);

	// Setup viewport covering draw_data->DisplayPos to draw_data->DisplayPos +
	// draw_data->DisplaySize
	gpu::set_viewport(cmd, {
							   .x = draw_data->DisplayPos.x,
							   .y = draw_data->DisplayPos.y,
							   .width = draw_data->DisplaySize.x,
							   .height = draw_data->DisplaySize.y,
							   .min_depth = 0.f,
							   .max_depth = 1.f,
						   });

	// Setup orthographic projection matrix cover draw_data->DisplayPos to
	// draw_data->DisplayPos + draw_data->DisplaySize
	ImVec2 min = draw_data->DisplayPos;
	ImVec2 max = ImVec2(draw_data->DisplayPos.x + draw_data->DisplaySize.x,
	                    draw_data->DisplayPos.y + draw_data->DisplaySize.y);
	float  proj[16];
	ortho_proj(proj, min.x, max.x, max.y, min.y);

	// Setup shader: vertex { float2 pos, float2 uv, u32 color }, fragment
	// shader sample color from 1 texture, multiply by vertex color.
	gpu::bind_pso(cmd, bd->pso);

	// Render command lists
	ImVec2 clip_off = draw_data->DisplayPos;
	ImVec2 clip_scale = draw_data->FramebufferScale;
	for (ImDrawList const* draw_list : draw_data->CmdLists)
	{
		ImDrawVert const* vtx_buffer =
			draw_list->VtxBuffer.Data; // vertex buffer generated by Dear ImGui
		ImDrawIdx const* idx_buffer =
			draw_list->IdxBuffer.Data; // index buffer generated by Dear ImGui

		gpu::GpuCpuRange<vtx> vertices = alloc.allocate<vtx>(draw_list->VtxBuffer.Size);
		// for (int32_t i {0}; i < draw_list->VtxBuffer.Size; ++i)
		// 	memcpy(vertices.cpu + i, vtx_buffer + i, sizeof(vtx));
		memcpy(vertices.cpu, vtx_buffer, draw_list->VtxBuffer.Size * sizeof(vtx));
		gpu::GpuCpuRange<ImDrawIdx> indices =
			alloc.allocate<ImDrawIdx>(draw_list->IdxBuffer.Size);
		memcpy(indices.cpu, idx_buffer, draw_list->IdxBuffer.Size * sizeof(ImDrawIdx));

		for (int cmd_i = 0; cmd_i < draw_list->CmdBuffer.Size; cmd_i++)
		{
			gpu::GpuCpuRange<root_args> root = alloc.allocate<root_args>();
			memcpy(root.cpu->proj, proj, 16 * sizeof(float));
			root.cpu->vertices = vertices.gpu;
			ImDrawCmd const* pcmd = &draw_list->CmdBuffer[cmd_i];
			// TODO
			if (pcmd->UserCallback)
			{
				/*if (pcmd->UserCallback == platform_io.DrawCallback_ResetRenderState)
				    MyEngineSetupSenderState();
				else
				    pcmd->UserCallback(draw_list, pcmd);*/
			}
			else
			{
				// Project scissor/clipping rectangles into framebuffer space
				// - Clipping coordinates are provided in imgui coordinates space:
				//   - For a given viewport, draw_data->DisplayPos == viewport->Pos
				//   and draw_data->DisplaySize == viewport->Size
				//   - In a single viewport application, draw_data->DisplayPos ==
				//   (0,0) and draw_data->DisplaySize == io.DisplaySize, but always
				//   use GetMainViewport()->Pos/Size instead of hardcoding those
				//   values.
				//   - In the interest of supporting multi-viewport applications (see
				//   'docking' branch on github),
				//     always subtract draw_data->DisplayPos from clipping bounds to
				//     convert them to your viewport space.
				// - Note that pcmd->ClipRect contains Min+Max bounds. Some graphics
				// API may use Min+Max, other may use Min+Size (size being Max-Min)
				ImVec2 clip_min((pcmd->ClipRect.x - clip_off.x) * clip_scale.x,
				                (pcmd->ClipRect.y - clip_off.y) * clip_scale.y);
				ImVec2 clip_max((pcmd->ClipRect.z - clip_off.x) * clip_scale.x,
				                (pcmd->ClipRect.w - clip_off.y) * clip_scale.y);
				if (clip_max.x <= clip_min.x || clip_max.y <= clip_min.y)
					continue;

				// We are using scissoring to clip some objects. All low-level
				// graphics API should support it.
				// - If your engine doesn't support scissoring yet, you may ignore
				// this at first. You will get some small glitches
				//   (some elements visible outside their bounds) but you can fix that
				//   once everything else works!
				gpu::set_scissor(cmd, {
										  .x = (int32)clip_min.x,
										  .y = (int32)clip_min.y,
										  .width = (uint32)(clip_max.x - clip_min.x),
										  .height = (uint32)(clip_max.y - clip_min.y),
									  });

				// The texture for the draw call is specified by pcmd->GetTexID().
				// The vast majority of draw calls will use the Dear ImGui texture
				// atlas, which value you have set yourself during initialization.
				root.cpu->tex_id = (int32_t)pcmd->GetTexID();
				printf("draw id=%d\n", (int)pcmd->GetTexID());

				// Render 'pcmd->ElemCount/3' indexed triangles.
				// By default the indices ImDrawIdx are 16-bit, you can change them to
				// 32-bit in imconfig.h if your engine doesn't support 16-bit indices.
				gpu::draw_indexed(cmd, root.gpu, gpu::gpu_range(indices),
				                  sizeof(ImDrawIdx) == 2 ? gpu::IndexType::uint16
				                                         : gpu::IndexType::uint32,
				                  pcmd->ElemCount, 1, pcmd->IdxOffset, pcmd->VtxOffset);
			}
		}
	}
}

void ImGui_ImplNoGraphicsAPI_UpdateTexture(ImTextureData* tex)
{
	NoGraphicsAPI_ctx* bd = (NoGraphicsAPI_ctx*)ImGui::GetIO().BackendRendererUserData;
	if (tex->Status == ImTextureStatus_WantCreate)
	{
		if (!bd->tex_cmd)
			bd->tex_cmd = gpu::begin_commands(bd->pool);

		gpu::PlacedTexture gpu_tex = bd->texture_allocator.allocate({
			.extent = {(uint32_t)tex->Width, (uint32_t)tex->Height, 1},
			.format = gpu::Format::rgba8_unorm,
			.usage =
				gpu::TextureUsage::sampled | gpu::TextureUsage::transfer_destination
        });

		gpu::initialize_texture(bd->tex_cmd, gpu_tex.texture);
		uint32_t const slot = ++bd->last_tex_id;
		gpu::write_texture_descriptor(bd->texture_desc_heap[0], slot, gpu_tex.texture,
		                              gpu::TextureDescriptorType::sampled);

		gpu::GpuCpuRange<gpu::byte> transfer =
			bd->transfer_allocator.allocate(tex->GetSizeInBytes());
		memcpy(transfer.cpu, tex->Pixels, tex->GetSizeInBytes());
		gpu::copy_memory_to_texture(bd->tex_cmd, gpu::gpu_range(transfer),
		                            gpu_tex.texture);
		barrier(bd->tex_cmd, gpu::Stage::transfer,
		        gpu::Access::transfer_read | gpu::Access::transfer_write,
		        gpu::Stage::fragment, gpu::Access::shader_read);

		bd->textures.push_back(gpu_tex);

		tex->BackendUserData = (void*)((size_t)bd->textures.Size - 1);
		tex->SetTexID(slot);
		tex->SetStatus(ImTextureStatus_OK);
		printf("create slot=%u  %dx%d  tex=%p\n", slot, tex->Width, tex->Height,
		       (void*)tex);
	}
	else if (tex->Status == ImTextureStatus_WantUpdates)
	{
		if (!bd->tex_cmd)
			bd->tex_cmd = gpu::begin_commands(bd->pool);

		update_rect(bd, tex, tex->UpdateRect.x, tex->UpdateRect.y, tex->UpdateRect.w,
		            tex->UpdateRect.h);
		// for (ImTextureRect const& r : tex->Updates)
		// 	update_rect(bd, tex, r.x, r.y, r.w, r.h);

		barrier(bd->tex_cmd, gpu::Stage::transfer,
		        gpu::Access::transfer_read | gpu::Access::transfer_write,
		        gpu::Stage::fragment, gpu::Access::shader_read);

		tex->SetStatus(ImTextureStatus_OK);
	}
	else if (tex->Status == ImTextureStatus_WantDestroy)
	{
		int32_t            tex_idx = (int)(size_t)tex->BackendUserData;
		gpu::PlacedTexture gpu_tex = bd->textures[tex_idx];
		bd->texture_allocator.free(gpu_tex);
		gpu::destroy_texture(gpu_tex.texture);

		tex->BackendUserData = 0;
		tex->SetTexID(ImTextureID_Invalid);
		tex->SetStatus(ImTextureStatus_Destroyed);
		printf("destroy id=%llu tex=%p\n", (unsigned long long)tex->TexID, (void*)tex);
	}
}