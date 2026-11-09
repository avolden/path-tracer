#include <NoGraphicsAPI/shader.slang>

struct RootArgs
{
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

    Texture2D<float4>   src = gpu_texture<Texture2D<float4>>(0);
    RWTexture2D<float4> dst = gpu_texture<RWTexture2D<float4>>(1);

	float4 col = src.Load(int3(id.x, id.y , 0));
	col.x *= (root.sample_count / (float)root.crt_sample);
	col.y *= (root.sample_count / (float)root.crt_sample);
	col.z *= (root.sample_count / (float)root.crt_sample);
	col = linear_to_gamma(col);

    dst[id.xy] = col;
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