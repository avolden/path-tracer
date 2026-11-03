#include <NoGraphicsAPI/shader.slang>

struct Vtx
{
	float2 pos;
	float2 uv;
	uint32_t col;
}

struct RootArgs
{
	Vtx* vertices;
	uint32_t padding0[2];
	float4x4 proj;
	int32_t tex_id;
};

GPU_ROOT(RootArgs, root);

struct VtxOut
{
	float4 pos : SV_Position;
	float4 col;
	float2 uv;
};

[shader("vertex")]
VtxOut vMain(uint vtxId : SV_VertexID)
{
	Vtx vtx = root.vertices[vtxId];
	VtxOut out;
	out.pos = mul(float4(vtx.pos, 0, 1), root.proj);
	out.uv = vtx.uv;
	out.col = unpackUnorm4x8ToFloat(vtx.col);

	return out;
}

[shader("fragment")]
float4 fMain(VtxOut in) : SV_Target
{
	Texture2D<float4> texture = gpu_texture<Texture2D<float4>>(root->tex_id);
    SamplerState sampler = gpu_sampler<SamplerState>(0);

	float4 tex = texture.Sample(sampler, in.uv);
	float4 col = tex * in.col;
	return col;
}