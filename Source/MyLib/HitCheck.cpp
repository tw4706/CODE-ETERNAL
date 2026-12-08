#include "HitCheck.h"
#include <algorithm>
#include <cfloat>
#include <cmath>

namespace
{
	//閾値
	constexpr float kEpsilon = 0.0001f;
}

Vector3 HitCheck::ClosestPointOnSegment(const Vector3& point, const Vector3& segStart, const Vector3& segEnd)
{
	Vector3 distance = segEnd - segStart;

	//0除算防止
	if (distance.LengthSq() < 0.0001f)return segStart;

	//線分上の点で開始地点から目的地までの進んだ距離
	float t = (point - segStart).Dot(distance) / distance.Dot(distance);

	//0.0f～1.0fにクランプ
	t = std::clamp(t, 0.0f, 1.0f);

	return segStart + distance * t;
}

void HitCheck::ClosestPointsSegmentSegment(const Vector3& a0, const Vector3& a1, const Vector3& b0, const Vector3& b1,
	Vector3& closestA, Vector3& closestB)
{
	Vector3 d1 = a1 - a0;	//線分Aの向き
	Vector3 d2 = b1 - b0;	//線分Bの向き
	Vector3 r = a0-b0;		//Bの始点からAの始点へのベクトル

	float a = d1.Dot(d1);
	float e = d2.Dot(d2);

	//両方とも点の場合はそれぞれの始点
	if (a < kEpsilon && e < kEpsilon)
	{
		closestA = a0;
		closestB = b0;
		return;
	}

	//Aだけ点の場合
	if (a < kEpsilon)
	{
		closestA = a0;
		closestB = ClosestPointOnSegment(a0, b0, b1);
		return;
	}

	//Bだけ点の場合
	if (e < kEpsilon)
	{
		closestA = ClosestPointOnSegment(b0, a0, a1);
		closestB = b0;
		return;
	}

	float b = d1.Dot(d2);
	float c = d1.Dot(r);
	float f = d2.Dot(r);

	//denomが0以上なら線分上の点を求める
	float denom = a * e - b * b;

	float s = 0.0f;

	//denomが0以上なら線分上の点を求める
	if (denom >= kEpsilon)
	{
		s = (b * f - c * e) / denom;
		s = std::clamp(s, 0.0f, 1.0f);
	}
	else
	{
		s = 0.0f;
	}

	float t = 0.0f;

	t = (b * s + f) / e;

	if (t < 0)
	{
		t = 0.0f;
		s = std::clamp(-c / a, 0.0f, 1.0f);
	}
	else if (t > 1)
	{
		t = 1.0f;
		s = std::clamp((b - c) / a, 0.0f, 1.0f);
	}

	//線分上の2点 P(s) と Q(t)
	closestA = a0 + d1 * s;
	closestB = b0 + d2 * t;
}

std::optional<Vector3> HitCheck::SegmentCapsule(const Vector3& segStart, const Vector3& segEnd, const Vector3& capA, const Vector3& capB, float capRadius)
{
	//線分上の最近点と、カプセルの芯の上の最近点
	Vector3 closestOnSeg;
	Vector3 closestOnCap;

	//お互いの最も近い2点を求める
	ClosestPointsSegmentSegment(segStart, segEnd, capA, capB, closestOnSeg, closestOnCap);

	//2点の距離が半径以下なら当たっている(線分上の点を当たった点として返す)
	if (SphereSphere(closestOnSeg, 0.0f, closestOnCap, capRadius)) return closestOnSeg;

	//当たっていなければ std::nullopt を返す
	return std::nullopt;
}

std::optional<Vector3> HitCheck::SegmentSphere(const Vector3& segStart, const Vector3& segEnd, const Vector3& center, float radius)
{
	//線分上の点を P(t) = segStart + dir * t (0≦t≦1) で表す
	//|P(t) - center|^2 = radius^2 を t について解くと
	//a*t^2 + 2*b*t + c = 0 の二次方程式になる
	Vector3 dir = segEnd - segStart;		//線分の向き(長さも含む)
	Vector3 toStart = segStart - center;	//球の中心から始点へのベクトル

	float a = dir.Dot(dir);
	float b = toStart.Dot(dir);
	float c = toStart.Dot(toStart) - radius * radius;

	//始点が球の中にある場合は始点で当たっている
	if (c <= 0.0f) return segStart;

	//長さ0の線分は点なので、球の外なら当たらない
	if (a < kEpsilon) return std::nullopt;

	//判別式が負なら直線が球と交わらない
	float discriminant = b * b - a * c;
	if (discriminant < 0.0f) return std::nullopt;

	//2つの解のうち小さい方が、球の表面に入る点
	float t = (-b - std::sqrt(discriminant)) / a;

	//線分の範囲外(球の手前で終わっている・球が後ろにある)なら当たらない
	if (t < 0.0f || t > 1.0f) return std::nullopt;

	return segStart + dir * t;
}

std::optional<HitInfo> HitCheck::SphereSphereHit(const Vector3& centerA, float radiusA, const Vector3& centerB, float radiusB)
{
	//BからAへのベクトル
	Vector3 diff = centerA - centerB;
	float radiusSum = radiusA + radiusB;

	//中心間の距離が半径の合計より大きければ当たっていない
	float distSq = diff.LengthSq();
	if (distSq > radiusSum * radiusSum) return std::nullopt;

	float dist = std::sqrt(distSq);

	HitInfo hit;
	//中心が完全に重なっている場合は方向が決まらないので上に押し出す
	hit.normal = (dist > kEpsilon) ? diff / dist : Vector3(0.0f, 1.0f, 0.0f);
	hit.depth = radiusSum - dist;
	return hit;
}

bool HitCheck::SphereSphere(const Vector3& centerA, float radiusA, const Vector3& centerB, float radiusB)
{
	//半径の合計
	float radiusSum = (radiusA + radiusB) * (radiusA + radiusB);

	//中心点からの距離が半径の合計より小さいと当たっている
	return (centerB - centerA).LengthSq() <= radiusSum;
}

