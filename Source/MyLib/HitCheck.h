#pragma once
#include "Vector3.h"
#include <optional>

//衝突情報
struct HitInfo
{
	//押し出し方向
	Vector3 normal;

	//めり込み量
	float depth = 0.0f;

	//床に当たったか
	bool isFloorHit = false;
};

//当たり判定の計算関数
namespace HitCheck
{
	/// <summary>
	/// 線分上で点に最も近い点を求める
	/// </summary>
	/// <param name="point">点</param>
	/// <param name="segStart">線分の始点</param>
	/// <param name="segEnd">線分の終点</param>
	/// <returns>線分上の最近点</returns>
	Vector3 ClosestPointOnSegment(const Vector3& point, const Vector3& segStart, const Vector3& segEnd);

	/// <summary>
	/// 2本の線分上で互いに最も近い2点を求める
	/// </summary>
	/// <param name="a0">線分Aの始点</param>
	/// <param name="a1">線分Aの終点</param>
	/// <param name="b0">線分Bの始点</param>
	/// <param name="b1">線分Bの終点</param>
	/// <param name="closestA">線分A上の最近点</param>
	/// <param name="closestB">線分B上の最近点</param>
	void ClosestPointsSegmentSegment(const Vector3& a0, const Vector3& a1, const Vector3& b0, const Vector3& b1,
		Vector3& closestA, Vector3& closestB);

	/// <summary>
	/// 線分とカプセルが当たった点を求める
	/// </summary>
	/// <param name="segStart">始点</param>
	/// <param name="segEnd">終点</param>
	/// <param name="capA">カプセルの線分の始点</param>
	/// <param name="capB">カプセルの線分の終点</param>
	/// <param name="capRadius">カプセルの半径</param>
	/// <returns>当たっていれば線分上の当たった点、当たっていなければstd::nullopt</returns>
	std::optional<Vector3> SegmentCapsule(const Vector3& segStart, const Vector3& segEnd,const Vector3& capA, const Vector3& capB, float capRadius);

	/// <summary>
	/// 線分と球が当たった点を求める
	/// </summary>
	/// <param name="segStart">始点</param>
	/// <param name="segEnd">終点</param>
	/// <param name="center">球の中心</param>
	/// <param name="radius">球の半径</param>
	/// <returns>当たっていれば線分が球の表面に入った点(始点が球の中なら始点)、当たっていなければstd::nullopt</returns>
	std::optional<Vector3> SegmentSphere(const Vector3& segStart, const Vector3& segEnd, const Vector3& center, float radius);

	/// <summary>
	/// 球と球の衝突情報を求める
	/// </summary>
	/// <param name="centerA">球Aの中心</param>
	/// <param name="radiusA">球Aの半径</param>
	/// <param name="centerB">球Bの中心</param>
	/// <param name="radiusB">球Bの半径</param>
	/// <returns>当たっていれば球Aから見た衝突情報、当たっていなければstd::nullopt</returns>
	std::optional<HitInfo> SphereSphereHit(const Vector3& centerA, float radiusA, const Vector3& centerB, float radiusB);

	/// <summary>
	/// 球と球の当たり判定
	/// </summary>
	/// <param name="centerA">球Aの中心</param>
	/// <param name="radiusA">球Aの半径</param>
	/// <param name="centerB">球Bの中心</param>
	/// <param name="radiusB">球Bの半径</param>
	/// <returns>当たっていればtrue</returns>
	bool SphereSphere(const Vector3& centerA, float radiusA, const Vector3& centerB, float radiusB);
}

