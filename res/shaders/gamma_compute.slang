#include <NoGraphicsAPI/shader.slang>

struct RootArgs
{
	float4* texture_src;
	uint32_t crt_sample;
	uint32_t sample_count;
	uint32_t width;
	uint32_t height;
};

GPU_ROOT(RootArgs, root, 16);

[shader("compute")]
[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= root.width || id.y >= root.height) return;

    RWTexture2D<float4> dst = gpu_texture<RWTexture2D<float4>>(0);

	float4 col = root.texture_src[(id.x) + (id.y * root.width)];
	col.x *= (root.sample_count / (float)root.crt_sample);
	col.y *= (root.sample_count / (float)root.crt_sample);
	col.z *= (root.sample_count / (float)root.crt_sample);
	col = linear_to_gamma(col);

    dst[id.xy] = col;
}

float4 linear_to_gamma(float4 in)
{
	float4 out = float4(0.f, 0.f, 0.f, in.w);
	if (in.x > 0)
		out.x = sqrt(in.x);
	if (in.y > 0)
		out.y = sqrt(in.y);
	if (in.z > 0)
		out.z = sqrt(in.z);

	return out;
}