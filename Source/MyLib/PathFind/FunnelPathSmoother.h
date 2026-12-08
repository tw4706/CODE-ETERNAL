#pragma once
#include "Vector3.h"
#include "NavMeshPolygon.h"
#include <vector>

class FunnelPathSmoother
{
public:

	/// <summary>
	/// ポリゴンの列から曲がり角だけを通る経路を作る
	/// </summary>
	/// <param name="start">開始位置</param>
	/// <param name="goal">目標位置</param>
	/// <param name="polyIds">通過するポリゴンのIdの列</param>
	/// <param name="polygons">ナビメッシュを構成する全ポリゴン</param>
	/// <returns>開始位置から目標位置までの座標のリスト</returns>
	std::vector<Vector3> Smooth(const Vector3& start, const Vector3& goal, float radius,
		const std::vector<int>& polyIds, const std::vector<NavMeshPolygon>& polygons) const;

private:

	//隣り合うポリゴンの共有辺
	struct Portal
	{
		Vector3 left;
		Vector3 right;
	};

	//2つのポリゴンの共有辺を求める
	bool FindSharedEdge(const NavMeshPolygon& from, const NavMeshPolygon& to, Portal& portal) const;

	//ポータルの列に糸を張るように経路を作る
	std::vector<Vector3> StringPull(const std::vector<Portal>& portals) const;

	//XZ平面での符号付き面積の2倍
	float TriArea2(const Vector3& a, const Vector3& b, const Vector3& c) const;

	//2点がほぼ同じ位置か
	bool IsSamePos(const Vector3& a, const Vector3& b) const;

	//idからポリゴンを検索する
	const NavMeshPolygon* FindPolygonById(int id, const std::vector<NavMeshPolygon>& polygons) const;
};

