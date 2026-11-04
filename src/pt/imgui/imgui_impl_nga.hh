#pragma once
#include <imgui.h>
#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <stdint.h>

void ImGui_ImplNoGraphicsAPI_Init(gpu::Device* device, unsigned char const* shader_bytes,
                                  uint32_t shader_size, char const* vert_entry,
                                  char const* frag_entry);
void ImGui_ImplNoGraphicsAPI_Shutdown();
void ImGui_ImplNoGraphicsAPI_NewFrame();
void ImGui_ImplNoGraphicsAPI_RenderDrawData(ImDrawData*         draw_data,
                                            gpu::CommandBuffer* cmd);

void ImGui_ImplNoGraphicsAPI_UpdateTexture(ImTextureData* tex);

struct nga_texture_id
{
	gpu::TextureDescriptorHeap* descriptor_heap;
	uint32_t                    index;
};