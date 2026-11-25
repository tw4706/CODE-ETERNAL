#pragma once
#include"Vector3.h"
#include "NavMeshPolygon.h"
#include<vector>

class AStarPathFinder
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	AStarPathFinder();

	/// <summary>
	/// ナビメッシュ上での経路を探索する
	/// </summary>
	/// <param name="startPolyId">開始ポリゴンのId</param>
	/// <param name="goalPolyId">目標ポリゴンのId</param>
	/// <param name="polygons">ナビメッシュを構成する全ポリゴン</param>
	/// <returns>通過するポリゴンの中心座標のリスト</returns>
	std::vector<int> FindPath(int startPolyId, int goalPolyId,
		const std::vector<NavMeshPolygon>& polygons);

private:

	struct AStarNode
	{
		//ポリゴンのId
		int id = -1;

		//計算用座標
		Vector3 pos;

		//実コスト
		//始点からゴールまでのコスト
		float gCost = 0.0f;

		//予測コスト
		//なにも考慮していない純粋な直線上での距離
		float hCost = 0.0f;

		//上記の実コストと予測コストを合計を出す関数
		//A*探索を用いた経路探索の場合は一番小さいマスを進む
		float fCost()const { return gCost + hCost; }
	};

	//openList内でfCostが一番小さいノードを優先させるための比較関数
	struct CompareFCost
	{
		bool operator()(const AStarNode& a, const AStarNode& b) const
		{
			return a.fCost() > b.fCost(); //小さい方を優先する
		}
	};

	//グリッドのマス目から終点までの2点間の直線距離を計算
	//ユークリッド距離で計算(中身はsqrtで計算している)
	//この計算を行うことで無駄に計算せず最短距離で敵が移動てくれる
	float Heuristic(const Vector3& a, const Vector3& b)const;

	//idからポリゴンを検索するヘルパー
	const NavMeshPolygon* FindPolygonById(int id, const std::vector<NavMeshPolygon>& polygons)const;
};

