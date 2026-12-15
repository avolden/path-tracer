#pragma once

namespace pt
{
	class mat4;

	struct vec4
	{
		vec4 add(vec4 rhs) const;
		vec4 add3(vec4 rhs) const;
		vec4 add(float rhs) const;
		vec4 add3(float rhs) const;

		vec4 neg() const;
		vec4 neg3() const;
		vec4 sub(vec4 rhs) const;
		vec4 sub3(vec4 rhs) const;
		vec4 sub(float rhs) const;
		vec4 sub3(float rhs) const;

		vec4 mul(mat4 const& rhs) const;
		vec4 mul(vec4 rhs) const;
		vec4 mul3(vec4 rhs) const;
		vec4 mul(float rhs) const;
		vec4 mul3(float rhs) const;

		vec4 div(vec4 rhs) const;
		vec4 div3(vec4 rhs) const;
		vec4 div(float rhs) const;
		vec4 div3(float rhs) const;

		bool eq(vec4 rhs) const;
		bool eq3(vec4 rhs) const;
		bool neq(vec4 rhs) const;
		bool neq3(vec4 rhs) const;

		vec4 cross3(vec4 vec) const;
		vec4 reflect3(vec4 n) const;
		vec4 refract3(vec4 n, float refr_val) const;

		vec4  norm() const;
		vec4  norm3() const;
		float dot(vec4 vec) const;
		float dot3(vec4 vec) const;

		float sq_len() const;
		float sq_len3() const;
		float len() const;
		float len3() const;

		vec4 homogenize() const;

		bool zero(float eps);
		bool zero3(float eps);

		float  operator[](int axis) const;
		float& operator[](int axis);

		float x {0.f};
		float y {0.f};
		float z {0.f};
		float w {0.f};
	};

}