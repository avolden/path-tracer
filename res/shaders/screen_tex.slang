#include <NoGraphicsAPI/shader.slang>

struct RootArgs
{
	uint32_t crt_sample;
	uint32_t sample_count;
};

GPU_ROOT(RootArgs, root);

static const float2 quad_pos[6] = {
	{-1.0f, -1.0f},
	{1.0f, -1.0f},
	{-1.0f, 1.0f},

	{1.0f, -1.0f},
	{1.0f, 1.0f},
	{-1.0f, 1.0f},
};

static const float2 quad_uv[6] = {
	{0.f, 0.f},
	{1.0f, 0.f},
	{0.f, 1.0f},

	{1.0f, 0.f},
	{1.0f, 1.0f},
	{0.f, 1.0f},
};

struct vertex_out
{
	float4 pos : SV_Position;
	float2 uv : TEXCOORD0;
};

[shader("vertex")]
vertex_out v_main(uint v_idx: SV_VertexID)
{
	vertex_out out;
	out.pos = float4(quad_pos[v_idx], 0.f, 1.f);
	out.uv = quad_uv[v_idx];
	return out;
}

[shader("fragment")]
float4 f_main(vertex_out in) : SV_Target0
{
	Texture2D<float4> texture = gpu_texture<Texture2D<float4>>(0);
    SamplerState sampler = gpu_sampler<SamplerState>(0);

	float4 col = texture.Sample(sampler, in.uv);
	col.x *= (root.sample_count / (float)root.crt_sample);
	col.y *= (root.sample_count / (float)root.crt_sample);
	col.z *= (root.sample_count / (float)root.crt_sample);
	col = linear_to_gamma(col);

	return col;
}

float4 linear_to_gamma(float4 in)
{
	float4 out = float4(0.f, 0.f, 0.f, 1.f);
	if (in.x > 0)
		out.x = sqrt(in.x);
	if (in.y > 0)
		out.y = sqrt(in.y);
	if (in.z > 0)
		out.z = sqrt(in.z);

	return out;
}