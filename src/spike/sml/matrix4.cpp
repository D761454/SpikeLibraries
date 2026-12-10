/*
----------------------------------------------------------------------

BSD 3-Clause License

Copyright (c) 2026, Cayden Andrews

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

----------------------------------------------------------------------
*/

#include <spike/sml/matrix4.h>

#include <cassert>
#include <cstdint>

#include <spike/sml/vector3.h>
#include <spike/sml/vector4.h>
#include <spike/sml/quaternion.h>
#include <spike/sml/frustumplane.h>
#include <spike/sml/sml_core.h>

namespace sml {
	matrix4 matrix4::identity = matrix4({
		1.f, 0.f, 0.f, 0.f,
		0.f, 1.f, 0.f, 0.f,
		0.f, 0.f, 1.f, 0.f,
		0.f, 0.f, 0.f, 1.f
	});

	matrix4 matrix4::zero = matrix4();

	sml::vector4 matrix4::GetColumn(const int32_t index) const {
		assert(index < 4 && "Index Out of Range! Column in range 0-3.");
		const int32_t base = index * 4;

		return { _data[base], _data[base+1], _data[base+2], _data[base+3] };
	}

	sml::vector4 matrix4::GetRow(const int32_t index) const {
		assert(index < 4 && "Index Out of Range! Column in range 0-3.");

		return { _data[index], _data[index + 4], _data[index + 8], _data[index + 12] };
	}

	void matrix4::SetColumn(const int32_t index, const sml::vector4& column) {
		assert(index < 4 && "Index Out of Range! Column in range 0-3.");
		const int32_t base = index * 4;
		_data[base] = column.x;
		_data[base + 1] = column.y;
		_data[base + 2] = column.z;
		_data[base + 3] = column.w;
	}

	void matrix4::SetRow(const int32_t index, const sml::vector4& row) {
		assert(index < 4 && "Index Out of Range! Column in range 0-3.");

		_data[index] = row.x;
		_data[index + 4] = row.y;
		_data[index + 8] = row.z;
		_data[index + 12] = row.w;
	}

	vector3	matrix4::GetPosition() const noexcept {
		return { _data[12], _data[13], _data[14] };
	}

	float matrix4::Determinant() const noexcept {
		// Determinant and Inverse use the standard 4x4 cofactor / adjugate method (robust double-precision internal)
		// Use the same intermediate cofactors as used in Inverse
		
		double m00 = _data[0], m10 = _data[1], m20 = _data[2], m30 = _data[3];
		double m01 = _data[4], m11 = _data[5], m21 = _data[6], m31 = _data[7];
		double m02 = _data[8], m12 = _data[9], m22 = _data[10], m32 = _data[11];
		double m03 = _data[12], m13 = _data[13], m23 = _data[14], m33 = _data[15];

		double inv0 = m11 * m22 * m33 - m11 * m23 * m32 - m21 * m12 * m33 + m21 * m13 * m32 + m31 * m12 * m23 - m31 * m13 * m22;
		double inv1 = -m10 * m22 * m33 + m10 * m23 * m32 + m20 * m12 * m33 - m20 * m13 * m32 - m30 * m12 * m23 + m30 * m13 * m22;
		double inv2 = m10 * m21 * m33 - m10 * m23 * m31 - m20 * m11 * m33 + m20 * m13 * m31 + m30 * m11 * m23 - m30 * m13 * m21;
		double inv3 = -m10 * m21 * m32 + m10 * m22 * m31 + m20 * m11 * m32 - m20 * m12 * m31 - m30 * m11 * m22 + m30 * m12 * m21;

		double det = m00 * inv0 + m01 * inv1 + m02 * inv2 + m03 * inv3;
		return (float)det;
	}

	matrix4 matrix4::Inverse() const noexcept {
		double m00 = _data[0], m10 = _data[1], m20 = _data[2], m30 = _data[3];
		double m01 = _data[4], m11 = _data[5], m21 = _data[6], m31 = _data[7];
		double m02 = _data[8], m12 = _data[9], m22 = _data[10], m32 = _data[11];
		double m03 = _data[12], m13 = _data[13], m23 = _data[14], m33 = _data[15];

		double inv[16];
		inv[0] = m11 * m22 * m33 - m11 * m23 * m32 - m21 * m12 * m33 + m21 * m13 * m32 + m31 * m12 * m23 - m31 * m13 * m22;
		inv[4] = -m10 * m22 * m33 + m10 * m23 * m32 + m20 * m12 * m33 - m20 * m13 * m32 - m30 * m12 * m23 + m30 * m13 * m22;
		inv[8] = m10 * m21 * m33 - m10 * m23 * m31 - m20 * m11 * m33 + m20 * m13 * m31 + m30 * m11 * m23 - m30 * m13 * m21;
		inv[12] = -m10 * m21 * m32 + m10 * m22 * m31 + m20 * m11 * m32 - m20 * m12 * m31 - m30 * m11 * m22 + m30 * m12 * m21;

		inv[1] = -m01 * m22 * m33 + m01 * m23 * m32 + m21 * m02 * m33 - m21 * m03 * m32 - m31 * m02 * m23 + m31 * m03 * m22;
		inv[5] = m00 * m22 * m33 - m00 * m23 * m32 - m20 * m02 * m33 + m20 * m03 * m32 + m30 * m02 * m23 - m30 * m03 * m22;
		inv[9] = -m00 * m21 * m33 + m00 * m23 * m31 + m20 * m01 * m33 - m20 * m03 * m31 - m30 * m01 * m23 + m30 * m03 * m21;
		inv[13] = m00 * m21 * m32 - m00 * m22 * m31 - m20 * m01 * m32 + m20 * m02 * m31 + m30 * m01 * m22 - m30 * m02 * m21;

		inv[2] = m01 * m12 * m33 - m01 * m13 * m32 - m11 * m02 * m33 + m11 * m03 * m32 + m31 * m02 * m13 - m31 * m03 * m12;
		inv[6] = -m00 * m12 * m33 + m00 * m13 * m32 + m10 * m02 * m33 - m10 * m03 * m32 - m30 * m02 * m13 + m30 * m03 * m12;
		inv[10] = m00 * m11 * m33 - m00 * m13 * m31 - m10 * m01 * m33 + m10 * m03 * m31 + m30 * m01 * m13 - m30 * m03 * m11;
		inv[14] = -m00 * m11 * m32 + m00 * m12 * m31 + m10 * m01 * m32 - m10 * m02 * m31 - m30 * m01 * m12 + m30 * m02 * m11;

		inv[3] = -m01 * m12 * m23 + m01 * m13 * m22 + m11 * m02 * m23 - m11 * m03 * m22 - m21 * m02 * m13 + m21 * m03 * m12;
		inv[7] = m00 * m12 * m23 - m00 * m13 * m22 - m10 * m02 * m23 + m10 * m03 * m22 + m20 * m02 * m13 - m20 * m03 * m12;
		inv[11] = -m00 * m11 * m23 + m00 * m13 * m21 + m10 * m01 * m23 - m10 * m03 * m21 - m20 * m01 * m13 + m20 * m03 * m11;
		inv[15] = m00 * m11 * m22 - m00 * m12 * m21 - m10 * m01 * m22 + m10 * m02 * m21 + m20 * m01 * m12 - m20 * m02 * m11;

		double det = m00 * inv[0] + m01 * inv[4] + m02 * inv[8] + m03 * inv[12];

		if (sml::abs(det) < 1e-8) {
			return matrix4::zero;
		}

		double invDet = 1.0 / det;
		matrix4 out;
		for (int32_t i = 0; i < 16; ++i) {
			out[i] = (float)(inv[i] * invDet);
		}
		return out;
	}

	bool matrix4::IsIdentity() const noexcept {
		return *this == matrix4::identity;
	}

	quaternion matrix4::Rotation() const noexcept {
		// Extract quaternion from the upper-left 3x3 rotation
		float m00 = _data[0], m01 = _data[4], m02 = _data[8];
		float m10 = _data[1], m11 = _data[5], m12 = _data[9];
		float m20 = _data[2], m21 = _data[6], m22 = _data[10];

		float trace = m00 + m11 + m22;
		float x, y, z, w;

		if (trace > 0.0f) {
			float s = (float)sml::sqrt(trace + 1.f) * 2.f; // s = 4*w
			w = 0.25f * s;
			x = (m21 - m12) / s;
			y = (m02 - m20) / s;
			z = (m10 - m01) / s;
		}
		else if ((m00 > m11) && (m00 > m22)) {
			float s = (float)sml::sqrt(1.0f + m00 - m11 - m22) * 2.f; // s = 4*x
			w = (m21 - m12) / s;
			x = 0.25f * s;
			y = (m01 + m10) / s;
			z = (m02 + m20) / s;
		}
		else if (m11 > m22) {
			float s = (float)sml::sqrt(1.0f + m11 - m00 - m22) * 2.f; // s = 4*y
			w = (m02 - m20) / s;
			x = (m01 + m10) / s;
			y = 0.25f * s;
			z = (m12 + m21) / s;
		}
		else {
			float s = (float)sml::sqrt(1.0f + m22 - m00 - m11) * 2.f; // s = 4*z
			w = (m10 - m01) / s;
			x = (m02 + m20) / s;
			y = (m12 + m21) / s;
			z = 0.25f * s;
		}

		return quaternion(x, y, z, w).Normalized();
	}

	vector3 matrix4::Scale() const noexcept {
		return {
			sml::sqrt(_data[0] * _data[0] + _data[1] * _data[1] + _data[2] * _data[2]),
			sml::sqrt(_data[4] * _data[4] + _data[5] * _data[5] + _data[6] * _data[6]),
			sml::sqrt(_data[8] * _data[8] + _data[9] * _data[9] + _data[10] * _data[10])
		};
	}

	matrix4 matrix4::Transpose() const noexcept {
		matrix4 out;
		for (int32_t r = 0; r < 4; ++r) {
			for (int32_t c = 0; c < 4; ++c) {
				out[c * 4 + r] = _data[r * 4 + c];
			}
		}
		return out;
	}

	vector3 matrix4::MultiplyPoint(const vector3& point) const noexcept {
		float x = (_data[0] * point.x) + (_data[4] * point.y) + (_data[8] * point.z) + (_data[12] * 1.0f);
		float y = (_data[1] * point.x) + (_data[5] * point.y) + (_data[9] * point.z) + (_data[13] * 1.0f);
		float z = (_data[2] * point.x) + (_data[6] * point.y) + (_data[10] * point.z) + (_data[14] * 1.0f);
		float w = (_data[3] * point.x) + (_data[7] * point.y) + (_data[11] * point.z) + (_data[15] * 1.0f);

		if (!sml::approx<float>(w, 0.f) && !sml::approx<float>(w, 1.f)) {
			x /= w; y /= w; z /= w;
		}
		return { x, y, z };
	}

	vector3 matrix4::MultiplyVector(const vector3& point) const noexcept {
		// Treat as direction (w = 0) - no translation
		return {
			(_data[0] * point.x) + (_data[4] * point.y) + (_data[8] * point.z),
			(_data[1] * point.x) + (_data[5] * point.y) + (_data[9] * point.z),
			(_data[2] * point.x) + (_data[6] * point.y) + (_data[10] * point.z)
		};
	}

	void matrix4::SetTRS(const vector3& pos, const quaternion& q, const vector3& s) noexcept {
		*this = matrix4::TRS(pos, q, s);
	}

	bool matrix4::ValidTRS() const noexcept {
		// Basic check: last row must be {0,0,0,1}
		if (!sml::approx<float>(_data[3], 0.f)) return false;
		if (!sml::approx<float>(_data[7], 0.f)) return false;
		if (!sml::approx<float>(_data[11], 0.f)) return false;
		if (!sml::approx<float>(_data[15], 1.f)) return false;
		return true;
	}

	void matrix4::Multiply(const matrix4& other) {
		*this = (*this) * other;
	}

	void matrix4::PreMultiply(const matrix4& other) {
		*this = other * (*this);
	}

	void matrix4::ApplyRotation(const quaternion& q, bool local) {
		matrix4 R = Rotate(q);
		if (local) {
			Multiply(R);
		}
		else {
			PreMultiply(R);
		}
	}

	void matrix4::ApplyTranslation(const vector3& t, bool local) {
		matrix4 T = Translate(t);
		if (local) {
			Multiply(T);
		}
		else {
			PreMultiply(T);
		}
	}

	void matrix4::ApplyScale(const vector3& s, bool local) {
		matrix4 S = Scale(s);
		if (local) {
			Multiply(S);
		}
		else {
			PreMultiply(S);
		}
	}

	matrix4 matrix4::Frustum(float left, float right, float bottom, float top, float zNear, float zFar) noexcept {
		matrix4 m;
		float A = (2.f * zNear) / (right - left);
		float B = (2.f * zNear) / (top - bottom);
		float C = (right + left) / (right - left);
		float D = (top + bottom) / (top - bottom);
		float E = -(zFar + zNear) / (zFar - zNear);
		float F = -(2.f * zFar * zNear) / (zFar - zNear);

		// set elements by (row, col) -> stored as data[col][row]
		m[0] = A; m[4] = 0; m[8] = C; m[12] = 0;
		m[1] = 0; m[5] = B; m[9] = D; m[13] = 0;
		m[2] = 0; m[6] = 0; m[10] = E; m[14] = F;
		m[3] = 0; m[7] = 0; m[11] = -1; m[15] = 0;
		return m;
	}

	matrix4 matrix4::Frustum(const FrustumPlane& frustum) noexcept {
		return Frustum(frustum.left, frustum.right, frustum.bottom, frustum.top, frustum.zNear, frustum.zFar);
	}

	matrix4 matrix4::LookAt(const vector3& from, const vector3& to, const vector3& up) noexcept {
		vector3 f = vector3::Normalize(vector3{ to.x - from.x, to.y - from.y, to.z - from.z });
		vector3 s = vector3::Normalize(vector3::Cross(f, up));
		vector3 u = vector3::Cross(s, f);

		matrix4 m;
		// rows written into column-major storage: data[col][row]
		m[0] = s.x; m[4] = s.y; m[8] = s.z; m[12] = -vector3::Dot(s, from);
		m[1] = u.x; m[5] = u.y; m[9] = u.z; m[13] = -vector3::Dot(u, from);
		m[2] = -f.x; m[6] = -f.y; m[10] = -f.z; m[14] = vector3::Dot(f, from);
		m[3] = 0; m[7] = 0; m[11] = 0; m[15] = 1;
		return m;
	}

	matrix4 matrix4::Ortho(float left, float right, float bottom, float top, float zNear, float zFar) noexcept {
		matrix4 m = matrix4::identity;
		float tx = -(right + left) / (right - left);
		float ty = -(top + bottom) / (top - bottom);
		float tz = -(zFar + zNear) / (zFar - zNear);

		m[0] = 2.0f / (right - left); m[4] = 0; m[8] = 0; m[12] = tx;
		m[1] = 0; m[5] = 2.0f / (top - bottom); m[9] = 0; m[13] = ty;
		m[2] = 0; m[6] = 0; m[10] = -2.0f / (zFar - zNear); m[14] = tz;
		m[3] = 0; m[7] = 0; m[11] = 0; m[15] = 1;
		return m;
	}

	matrix4 matrix4::Ortho(FrustumPlane fPlane) noexcept {
		return Ortho(fPlane.left, fPlane.right, fPlane.bottom, fPlane.top, fPlane.zNear, fPlane.zFar);
	}

	matrix4 matrix4::Perspective(float fov, float aspect, float zNear, float zFar) noexcept {
		float rad = (float)(fov * sml::Deg2Rad);
		float f = 1.0f / (float)sml::tan(rad / 2.0f);

		matrix4 m = matrix4::identity;
		m[0] = f / aspect; m[4] = 0; m[8] = 0; m[12] = 0;
		m[1] = 0; m[5] = f; m[9] = 0; m[13] = 0;
		m[2] = 0; m[6] = 0; m[10] = (zFar + zNear) / (zNear - zFar); m[14] = (2.0f * zFar * zNear) / (zNear - zFar);
		m[3] = 0; m[7] = 0; m[11] = -1.0f; m[15] = 0;
		return m;
	}

	matrix4 matrix4::Rotate(const quaternion& q) noexcept {
		float x = q[0], y = q[1], z = q[2], w = q[3];
		float xx = x * x, yy = y * y, zz = z * z;
		float xy = x * y, xz = x * z, yz = y * z;
		float wx = w * x, wy = w * y, wz = w * z;

		matrix4 m;
		m[0] = 1.0f - 2.0f * (yy + zz);	 m[4] = 2.0f * (xy - wz);			m[8] = 2.0f * (xz + wy);			m[12] = 0;
		m[1] = 2.0f * (xy + wz);         m[5] = 1.0f - 2.0f * (xx + zz);	m[9] = 2.0f * (yz - wx);			m[13] = 0;
		m[2] = 2.0f * (xz - wy);         m[6] = 2.0f * (yz + wx);			m[10] = 1.0f - 2.0f * (xx + yy);	m[14] = 0;
		m[3] = 0;                        m[7] = 0;							m[11] = 0;							m[15] = 1;
		return m;
	}

	void matrix4::Rotate(matrix4& m, const quaternion& q) noexcept {
		m = Rotate(q);
	}

	matrix4 matrix4::Scale(const vector3& vector) noexcept {
		matrix4 m;
		m[0] = vector.x; m[4] = 0;        m[8] = 0;			m[12] = 0;
		m[1] = 0;        m[5] = vector.y; m[9] = 0;			m[13] = 0;
		m[2] = 0;        m[6] = 0;        m[10] = vector.z; m[14] = 0;
		m[3] = 0;        m[7] = 0;        m[11] = 0;        m[15] = 1;
		return m;
	}

	void matrix4::Scale(matrix4& m, const vector3& vector) noexcept {
		m = Scale(vector);
	}

	matrix4 matrix4::Translate(const vector3& vector) noexcept {
		matrix4 m = matrix4::identity;
		m[12] = vector.x;
		m[13] = vector.y;
		m[14] = vector.z;
		return m;
	}

	void matrix4::Translate(matrix4& m, const vector3& vector) noexcept {
		m = Translate(vector);
	}

	matrix4 matrix4::TRS(const vector3& pos, const quaternion& q, const vector3& s) noexcept {
		// Apply scale then rotation then translation: T * R * S
		matrix4 S = Scale(s);
		matrix4 R = Rotate(q);
		matrix4 T = Translate(pos);
		return T * (R * S);
	}

	matrix4 matrix4::operator+(const matrix4& other) const {
		return matrix4({
			_data[0] + other[0], _data[1] + other[1], _data[2] + other[2], _data[3] + other[3],
			_data[4] + other[4], _data[5] + other[5], _data[6] + other[6], _data[7] + other[7],
			_data[8] + other[8], _data[9] + other[9], _data[10] + other[10], _data[11] + other[11],
			_data[12] + other[12], _data[13] + other[13], _data[14] + other[14], _data[15] + other[15]
		});
	}

	matrix4 matrix4::operator-(const matrix4& other) const {
		return matrix4({
			_data[0] - other[0], _data[1] - other[1], _data[2] - other[2], _data[3] - other[3],
			_data[4] - other[4], _data[5] - other[5], _data[6] - other[6], _data[7] - other[7],
			_data[8] - other[8], _data[9] - other[9], _data[10] - other[10], _data[11] - other[11],
			_data[12] - other[12], _data[13] - other[13], _data[14] - other[14], _data[15] - other[15]
		});
	}

	matrix4 matrix4::operator*(const float& scalar) const {
		return matrix4({
			_data[0] * scalar, _data[1] * scalar, _data[2] * scalar, _data[3] * scalar,
			_data[4] * scalar, _data[5] * scalar, _data[6] * scalar, _data[7] * scalar,
			_data[8] * scalar, _data[9] * scalar, _data[10] * scalar, _data[11] * scalar,
			_data[12] * scalar, _data[13] * scalar, _data[14] * scalar, _data[15] * scalar
		});
	}

	matrix4 matrix4::operator*(const matrix4& other) const {
		matrix4 out;
		for (int32_t c = 0; c < 4; ++c) {
			for (int32_t r = 0; r < 4; ++r) {
				float sum = 0.0f;
				for (int32_t k = 0; k < 4; ++k) {
					sum += _data[k * 4 + r] * other[c * 4 + k];
				}
				out[c * 4 + r] = sum;
			}
		}
		return out;
	}

	vector3 matrix4::operator*(const vector3& other) const {
		return {
			(_data[0] * other.x) + (_data[4] * other.y) + (_data[8] * other.z) + (_data[12] * 1.0f),
			(_data[1] * other.x) + (_data[5] * other.y) + (_data[9] * other.z) + (_data[13] * 1.0f),
			(_data[2] * other.x) + (_data[6] * other.y) + (_data[10] * other.z) + (_data[14] * 1.0f)
		};
	}

	bool matrix4::operator==(const matrix4& other) const {
		return {
			_data[0] == other[0] && _data[4] == other[4] && _data[8] == other[8] && _data[12] == other[12] &&
			_data[1] == other[1] && _data[5] == other[5] && _data[9] == other[9] && _data[13] == other[13] &&
			_data[2] == other[2] && _data[6] == other[6] && _data[10] == other[10] && _data[14] == other[14] &&
			_data[3] == other[3] && _data[7] == other[7] && _data[11] == other[11] && _data[15] == other[15]
		};
	}

	bool matrix4::operator!=(const matrix4& other) const {
		return {
			_data[0] != other[0] || _data[4] != other[4] || _data[8] != other[8] || _data[12] != other[12] ||
			_data[1] != other[1] || _data[5] != other[5] || _data[9] != other[9] || _data[13] != other[13] ||
			_data[2] != other[2] || _data[6] != other[6] || _data[10] != other[10] || _data[14] != other[14] ||
			_data[3] != other[3] || _data[7] != other[7] || _data[11] != other[11] || _data[15] != other[15]
		};
	}
}