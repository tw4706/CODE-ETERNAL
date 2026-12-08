#include "Vector3.h"
#include <cmath>

Vector3::Vector3() :
	x(0.0f), y(0.0f), z(0.0f)
{
}

Vector3::Vector3(float x, float y, float z) :
	x(x), y(y), z(z)
{
}

Vector3::Vector3(const VECTOR& v):
	x(v.x),y(v.y),z(v.z)
{
}

Vector3 Vector3::operator-() const 
{
	return Vector3(-x, -y, -z); //全ての成分を反転して返す
}

//ベクトルの足し算
Vector3 Vector3::operator+(const Vector3& other) const
{
	return Vector3(x + other.x, y + other.y, z + other.z);
}

//ベクトルの引き算
Vector3 Vector3::operator-(const Vector3& other) const
{
	return Vector3(x - other.x, y - other.y, z - other.z);
}

//ベクトルの掛け算
Vector3 Vector3::operator*(float scalar) const
{
	return Vector3(x * scalar, y * scalar, z * scalar);
}

//ベクトルの割り算
Vector3 Vector3::operator/(float scalar) const
{
	return Vector3(x / scalar, y / scalar, z / scalar);
}

Vector3& Vector3::operator+=(const Vector3& other)
{
	x += other.x;
	y += other.y;
	z += other.z;
	return *this;
}

Vector3& Vector3::operator-=(const Vector3& other)
{
	x -= other.x;
	y -= other.y;
	z -= other.z;
	return *this;
}

Vector3& Vector3::operator*=(float scalar)
{
	x *= scalar;
	y *= scalar;
	z *= scalar;
	return *this;
}

Vector3& Vector3::operator/=(float scalar)
{
	x /= scalar;
	y /= scalar;
	z /= scalar;
	return *this;
}

//ベクトルの正規化
Vector3 Vector3::Normalize() const
{
	float length = Length();

	if (length < 0.0001f)
	{
		return Vector3(0.0f, 0.0f, 0.0f);
	}

	return Vector3(x / length, y / length, z / length);
}

//ベクトルの長さ
float Vector3::Length() const
{
	return std::sqrt(LengthSq());
}

//長さの二乗
float Vector3::LengthSq() const
{
	return x * x + y * y + z * z;
}

//内積
float Vector3::Dot(const Vector3& other) const
{
	return x * other.x + y * other.y + z * other.z;
}

//外積
Vector3 Vector3::Cross(const Vector3& other) const
{
	return Vector3(
		y * other.z - z * other.y,
		z * other.x - x * other.z,
		x * other.y - y * other.x);
}

Vector3 Vector3::Lerp(const Vector3& a, const Vector3& b, float t)
{
	return a + (b - a) * t;
}

float Vector3::Lerp(float a, float b, float t)
{
	return a + (b - a) * t;
}
