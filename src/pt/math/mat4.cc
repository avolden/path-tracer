#include "mat4.hh"

#include "vec4.hh"

#include <math.h>
#include <string.h>

namespace pt
{
	// clang-format off

	mat4 mat4::identity {
		1.f, 0.f, 0.f, 0.f,
		0.f, 1.f, 0.f, 0.f,
		0.f, 0.f, 1.f, 0.f,
		0.f, 0.f, 0.f, 1.f
	};

	// clang-format on

	mat4 mat4::scale(vec4 scale)
	{
		// clang-format off
		return {
			scale.x, 0.f,     0.f,     0.f,
			0.f,     scale.y, 0.f,     0.f,
			0.f,     0.f,     scale.z, 0.f,
			0.f,     0.f,     0.f,     1.f,
		};
		// clang-format on
	}

	mat4 mat4::rotate(vec4 axis, float angle)
	{
		float a_cos {cosf(angle)};
		float a_sin {sinf(angle)};
		float inv_cos {1 - a_cos};

		mat4 res {mat4::identity};

		res[0][0] = axis.x * axis.x * inv_cos + a_cos;
		res[0][1] = axis.y * axis.x * inv_cos - axis.z * a_sin;
		res[0][2] = axis.z * axis.x * inv_cos + axis.y * a_sin;

		res[1][0] = axis.x * axis.y * inv_cos + axis.z * a_sin;
		res[1][1] = axis.y * axis.y * inv_cos + a_cos;
		res[1][2] = axis.z * axis.y * inv_cos - axis.x * a_sin;

		res[2][0] = axis.x * axis.z * inv_cos - axis.y * a_sin;
		res[2][1] = axis.y * axis.z * inv_cos + axis.x * a_sin;
		res[2][2] = axis.z * axis.z * inv_cos + a_cos;

		return res;
	}

	mat4 mat4::translate(vec4 trans)
	{
		// clang-format off
		return {
			1.f, 0.f, 0.f, 0.f,
			0.f, 1.f, 0.f, 0.f,
			0.f, 0.f, 1.f, 0.f,
			trans.x, trans.y, trans.z, 1.f,
		};
		// clang-format on
	}

	mat4 mat4::persp_proj(float near, float far, float asp_ratio, float fov,
	                      fov_axis axis)
	{
		// TODO Homogeneous flag (z [-1; +1] or z [0 ; 1])
		float fov_tan = tanf(fov / 2.f);
		float r;
		float t;
		if (axis == fov_axis::y)
		{
			t = fov_tan;
			r = t * asp_ratio;
		}
		else
		{
			r = fov_tan;
			t = r / asp_ratio;
		}

		float nf = (far) / (far - near);
		float nf2 = -(far * near) / (far - near);

		// clang-format off
		return {
			1.f / r, 0.f,       0.f,  0.f,
			0.f,      1.f / t, 0.f,  0.f,
			0.f,      0.f,       nf,   1.f,
			0.f,      0.f,       nf2, 0.f

		};
		// clang-format on
	}

	mat4 mat4::ortho_proj(float near, float far, float l, float r, float t, float b)
	{
		// TODO Fix
		float rl = -(r + l) / (r - l);
		float tb = -(t + b) / (t - b);
		float nf = 1 / (near - far);
		float nf2 = (near) / (near - far);
		// clang-format off
		return {
			2 / (r - l), 0.f,          0.f, 0.f,
			0.f,         -2 / (t - b), 0.f, 0.f,
			0.f,         0.f,          nf,  0.f,
			rl,          tb,           nf2, 1.f
		};
		// clang-format on
	}

	mat4::mat4()
	{
		memset(arr_, 0, 16 * sizeof(float));
	}

	mat4::mat4(float arr[4][4])
	{
		memcpy(arr_, arr, 16 * sizeof(float));
	}

	mat4::mat4(float arr[16])
	{
		memcpy(arr_, arr, 16 * sizeof(float));
	}

	mat4::mat4(std::initializer_list<float> arr)
	{
		memcpy(arr_, arr.begin(), 16 * sizeof(float));
	}

	float* mat4::operator[](uint8_t i) &
	{
		return arr_[i];
	}

	float const* mat4::operator[](uint8_t i) const&
	{
		return arr_[i];
	}

	mat4 mat4::operator*(mat4 const& other) const
	{
		mat4 res;

		for (uint32_t i {0}; i < 4; ++i)
		{
			for (uint32_t j {0}; j < 4; ++j)
			{
				res[i][j] += (*this)[i][0] * other[0][j];
				res[i][j] += (*this)[i][1] * other[1][j];
				res[i][j] += (*this)[i][2] * other[2][j];
				res[i][j] += (*this)[i][3] * other[3][j];
			}
		}
		return res;
	}

	mat4 mat4::transpose() const
	{
		return {
			(*this)[0][0], (*this)[1][0], (*this)[2][0], (*this)[3][0],
			(*this)[0][1], (*this)[1][1], (*this)[2][1], (*this)[3][1],
			(*this)[0][2], (*this)[1][2], (*this)[2][2], (*this)[3][2],
			(*this)[0][3], (*this)[1][3], (*this)[2][3], (*this)[3][3],
		};
	}

	mat4 mat4::inverse() const
	{
		mat4 res;

		float m00 = arr_[0][0];
		float m01 = arr_[0][1];
		float m02 = arr_[0][2];
		float m03 = arr_[0][3];
		float m10 = arr_[1][0];
		float m11 = arr_[1][1];
		float m12 = arr_[1][2];
		float m13 = arr_[1][3];
		float m20 = arr_[2][0];
		float m21 = arr_[2][1];
		float m22 = arr_[2][2];
		float m23 = arr_[2][3];
		float m30 = arr_[3][0];
		float m31 = arr_[3][1];
		float m32 = arr_[3][2];
		float m33 = arr_[3][3];

		auto det33 = [](float m00, float m01, float m02, float m10, float m11, float m12,
		                float m20, float m21, float m22)
		{
			return (m00 * (m11 * m22 - m21 * m12)) - (m01 * (m10 * m22 - m20 * m12)) +
			       (m02 * (m10 * m21 - m20 * m11));
		};

		float inv_det =
			1.f / ((m00 * (m11 * (m22 * m33 - m32 * m23) - m12 * (m21 * m33 - m31 * m23) +
		                   m13 * (m21 * m32 - m31 * m22))) -
		           (m01 * (m10 * (m22 * m33 - m32 * m23) - m12 * (m20 * m33 - m30 * m23) +
		                   m13 * (m20 * m32 - m30 * m22))) +
		           (m02 * (m10 * (m21 * m33 - m31 * m23) - m11 * (m20 * m33 - m30 * m23) +
		                   m13 * (m20 * m31 - m30 * m21))) -
		           (m03 * (m10 * (m21 * m32 - m31 * m22) - m11 * (m20 * m32 - m30 * m22) +
		                   m12 * (m20 * m31 - m30 * m21))));

		res[0][0] = det33(m11, m12, m13, m21, m22, m23, m31, m32, m33) * inv_det;
		res[0][1] = -det33(m01, m02, m03, m21, m22, m23, m31, m32, m33) * inv_det;
		res[0][2] = det33(m01, m02, m03, m11, m12, m13, m31, m32, m33) * inv_det;
		res[0][3] = -det33(m01, m02, m03, m11, m12, m13, m21, m22, m23) * inv_det;

		res[1][0] = -det33(m10, m12, m13, m20, m22, m23, m30, m32, m33) * inv_det;
		res[1][1] = det33(m00, m02, m03, m20, m22, m23, m30, m32, m33) * inv_det;
		res[1][2] = -det33(m00, m02, m03, m10, m12, m13, m30, m32, m33) * inv_det;
		res[1][3] = det33(m00, m02, m03, m10, m12, m13, m20, m22, m23) * inv_det;

		res[2][0] = det33(m10, m11, m13, m20, m21, m23, m30, m31, m33) * inv_det;
		res[2][1] = -det33(m00, m01, m03, m20, m21, m23, m30, m31, m33) * inv_det;
		res[2][2] = det33(m00, m01, m03, m10, m11, m13, m30, m31, m33) * inv_det;
		res[2][3] = -det33(m00, m01, m03, m10, m11, m13, m20, m21, m23) * inv_det;

		res[3][0] = -det33(m10, m11, m12, m20, m21, m22, m30, m31, m32) * inv_det;
		res[3][1] = det33(m00, m01, m02, m20, m21, m22, m30, m31, m32) * inv_det;
		res[3][2] = -det33(m00, m01, m02, m10, m11, m12, m30, m31, m32) * inv_det;
		res[3][3] = det33(m00, m01, m02, m10, m11, m12, m20, m21, m22) * inv_det;

		return res;
	}
}