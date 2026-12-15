#include "material.hh"

#include "hit_record.hh"
#include "hittable.hh"
#include "math/math.hh"
#include "math/ray.hh"
#include "math/vec4.hh"
#include <math.h>

namespace pt
{
	namespace
	{
		float reflectance(float cos, float refr_val)
		{
			float r0 = (1 - refr_val) / (1 + refr_val);
			r0 = r0 * r0;
			return r0 + (1 - r0) * powf(1 - cos, 5);
		}
	}

	material::material(lambertian_params const& params)
	: lambertian {params}
	, t {type::lambertian}
	{}

	material::material(metal_params const& params)
	: metal {params}
	, t {type::metal}
	{}

	material::material(dielectric_params const& params)
	: dielectric {params}
	, t {type::dielectric}
	{}

	bool material::scatter(ray const& r, hit_record const& hit, vec4& col, ray& scattered)
	{
		switch (t)
		{
			case type::lambertian:
			{
				vec4 dir = hit.n.add3(math::vec_rand_unit());
				// if (dir.zero3(1e-8))
				// 	dir = hit.n;
				scattered = {hit.p, dir};
				col = lambertian.albedo;
				return true;
			}
			case type::metal:
			{
				vec4 dir = r.dir.reflect3(hit.n);
				dir = dir.norm3().add3(math::vec_rand_unit().mul3(metal.fuzz));
				scattered = {hit.p, dir};
				col = metal.albedo;
				return true;
			}
			case type::dielectric:
			{
				col = {1.0, 1.0, 1.0, 1.0};
				float ri =
					hit.front_face ? (1.f / dielectric.refr_val) : dielectric.refr_val;

				vec4  dir = r.dir.norm3();
				float cos_theta = fminf(dir.neg3().dot3(hit.n), 1.f);
				float sin_theta = sqrtf(1.f - cos_theta * cos_theta);

				if (ri * sin_theta > 1.f || reflectance(cos_theta, ri) > math::rand())
					dir = dir.reflect3(hit.n);
				else
					dir = dir.refract3(hit.n, ri);
				scattered = {hit.p, dir};
				return true;
			}
		}
		return false;
	}
}