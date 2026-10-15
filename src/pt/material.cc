#include "material.hh"

#include "hittable.hh"
#include "math/ray.hh"
#include "math/vec4.hh"

namespace pt
{
	bool material::scatter(ray const& r, hit_record const& hit, vec4& col, ray& scattered)
	{
		return false;
	}
}