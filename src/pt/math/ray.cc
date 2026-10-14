#include "ray.hh"

#include "aabb.hh"
#include "plane.hh"
#include "range.hh"
#include "sphere.hh"
#include "vec4.hh"

#include <float.h>
#include <math.h>

namespace pt
{

	vec4 ray::at(float t) const
	{
		return o.add3(dir.mul3(t));
	}

	float ray::intersects(sphere const& s, range const& r) const
	{
		vec4  oc = s.o.sub3(o);
		float a = dir.sq_len();
		// float b = -2.f * dir.dot3(oc);
		float h = dir.dot3(oc);
		float c = oc.sq_len() - s.r * s.r;

		float disc = h * h - a * c;

		float t = -1;
		if (disc >= 0)
		{
			t = (h - sqrtf(disc)) / (a);
			if (!r.surrounds(t))
			{
				t = (h + sqrtf(disc)) / (a);
				if (!r.surrounds(t))
					t = -1;
			}
		}

		return t;
	}

	/*float ray::intersects(plane const& p) const
	{
	    if (dir.dot3(p.n) > 0)
	        return -1.f;

	    float dist = (p.o.sub(o)).dot3(p.n) / (dir.dot3(p.n));

	    if (dist < 0 || dist > dist)
	        return -1.f;

	    vec4 point = o.add(dir.mul(dist));

	    vec4 point_dir = point.sub(p.o);

	    bool hit_x = fabs(point_dir.x) < p.size;
	    bool hit_y = fabs(point_dir.y) < p.size;
	    bool hit_z = fabs(point_dir.z) < p.size;

	    if (!hit_x || !hit_y || !hit_z)
	        return -1.f;

	    return dist;
	}

	float ray::intersects(aabb const& a) const
	{
	    vec4 aabb_min = a.min();
	    vec4 aabb_max = a.max();

	    float t1_x = (aabb_min.x - o.x) / dir.x;
	    float t2_x = (aabb_max.x - o.x) / dir.x;
	    float tmin_x = fmin(t1_x, t2_x);
	    float tmax_x = fmax(t1_x, t2_x);

	    float t1_y = (aabb_min.y - o.y) / dir.y;
	    float t2_y = (aabb_max.y - o.y) / dir.y;
	    float tmin_y = fmin(t1_y, t2_y);
	    float tmax_y = fmax(t1_y, t2_y);

	    float t1_z = (aabb_min.z - o.z) / dir.z;
	    float t2_z = (aabb_max.z - o.z) / dir.z;
	    float tmin_z = fmin(t1_z, t2_z);
	    float tmax_z = fmax(t1_z, t2_z);

	    float enter = fmax(tmin_x, fmax(tmin_y, tmin_z));
	    float exit = fmin(tmax_x, fmin(tmax_y, tmax_z));

	    if (enter >= 0 && exit >= 0 && enter <= exit)
	        return enter;

	    return -1;
	}*/
}