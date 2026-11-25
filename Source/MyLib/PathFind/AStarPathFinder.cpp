#include "AStarPathFinder.h"
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <cmath>

AStarPathFinder::AStarPathFinder()
{
}

std::vector<int> AStarPathFinder::FindPath(int startPolyId, int goalPolyId, const std::vector<NavMeshPolygon>& polygons)
{
	std::vector<int> idPath;

	const NavMeshPolygon* startPoly = FindPolygonById(startPolyId, polygons);
	const NavMeshPolygon* goalPoly = FindPolygonById(goalPolyId, polygons);

	//開始/目標ポリゴンが見つからない場合は探索不可
	if (!startPoly || !goalPoly)
	{
		return idPath;
	}

	//まだ調べていないノードを、fCostが小さい順に取り出すための優先度付きキュー
	std::priority_queue<AStarNode, std::vector<AStarNode>, CompareFCost> openList;

	//あるIdまでの最小gCostを記録しておく
	std::unordered_map<int, float> bestGCost;

	//経路復元用:どのIdからそのIdに来たか
	std::unordered_map<int, int> cameFrom;

	//開始ノードをOpenListに追加
	AStarNode startNode;
	startNode.id = startPoly->id;
	startNode.pos = startPoly->center;
	startNode.gCost = 0.0f;
	startNode.hCost = Heuristic(startPoly->center, goalPoly->center);

	openList.push(startNode);
	bestGCost[startPoly->id] = 0.0f;

	while (!openList.empty())
	{
		AStarNode current = openList.top();
		openList.pop();

		//ゴールに到達したら経路を復元して終了
		if (current.id == goalPolyId)
		{
			int id = current.id;
			idPath.push_back(id);

			while (cameFrom.count(id))
			{
				id = cameFrom[id];
				idPath.push_back(id);
			}

			//cameFromは逆向きにたどっているので反転させる
			std::reverse(idPath.begin(), idPath.end());

			return idPath;
		}

		//既に、より良い経路でこのノードに到達済みなら、古い方は無視する
		//(priority_queueからは同じIdが複数回出てくることがあるための対策)
		if (current.gCost > bestGCost[current.id])
		{
			continue;
		}

		const NavMeshPolygon* currentPoly = FindPolygonById(current.id, polygons);
		if (!currentPoly) continue;

		//隣接ポリゴンを1つずつ調べる
		for (int neighborId : currentPoly->nearPolygonIds)
		{
			const NavMeshPolygon* neighborPoly = FindPolygonById(neighborId, polygons);
			if (!neighborPoly) continue;

			//現在地から隣接ポリゴンまでの実コストを加算
			float tentativeGCost = current.gCost + Heuristic(currentPoly->center, neighborPoly->center);

			//まだ訪れていない、またはより良い経路が見つかった場合のみ更新
			if (!bestGCost.count(neighborId) || tentativeGCost < bestGCost[neighborId])
			{
				bestGCost[neighborId] = tentativeGCost;
				cameFrom[neighborId] = current.id;

				AStarNode neighborNode;
				neighborNode.id = neighborId;
				neighborNode.pos = neighborPoly->center;
				neighborNode.gCost = tentativeGCost;
				neighborNode.hCost = Heuristic(neighborPoly->center, goalPoly->center);

				openList.push(neighborNode);
			}
		}
	}

	//openListが空になってもゴールに辿り着けなかった=経路なし
	return idPath;
}

float AStarPathFinder::Heuristic(const Vector3& a, const Vector3& b) const
{
	//斜め移動を考慮したユークリッド距離
	float dx = static_cast<float>(b.x - a.x);
	float dz = static_cast<float>(b.z - a.z);
	return std::sqrt(dx * dx + dz * dz);
}

const NavMeshPolygon* AStarPathFinder::FindPolygonById(int id, const std::vector<NavMeshPolygon>& polygons) const
{
	//すべてのナビメッシュのポリゴンを探す
	for (const auto& poly : polygons)
	{
		if (poly.id == id) return &poly;
	}
	return nullptr;
}
