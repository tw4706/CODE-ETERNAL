#include "FunnelPathSmoother.h"
#include <utility>

namespace
{
	//同じ頂点とみなす距離
	constexpr float kSameVertexDistance = 1.0f;

	//同じ位置とみなす距離
	constexpr float kSamePosDistance = 0.01f;
}

std::vector<Vector3> FunnelPathSmoother::Smooth(const Vector3& start, const Vector3& goal,float radius,
	const std::vector<int>& polyIds, const std::vector<NavMeshPolygon>& polygons) const
{
	std::vector<Portal> portals;

	//開始位置を幅0のポータルにする
	portals.push_back({ start, start });

	//通過するポリゴン同士の共有辺をポータルにする
	for (size_t i = 0; i + 1 < polyIds.size(); ++i)
	{
		const NavMeshPolygon* from = FindPolygonById(polyIds[i], polygons);
		const NavMeshPolygon* to = FindPolygonById(polyIds[i + 1], polygons);
		if (!from || !to) continue;

		Portal portal;

		if (FindSharedEdge(*from, *to, portal))
		{
			//ポータルの幅を半径分狭める
			Vector3 edge = portal.right - portal.left;
			edge.y = 0.0f;
			float edgeLength = edge.Length();
			if (edgeLength > radius * 2.0f)
			{
				Vector3 edgeDir = edge / edgeLength;
				portal.left += edgeDir * radius;
				portal.right -= edgeDir * radius;
			}
			else
			{
				// 狭すぎるときは真ん中を通す
				Vector3 centerPos = (portal.left + portal.right) * 0.5f;
				portal.left = portal.right = centerPos;
			}

			portals.push_back(portal);
		}
	}

	//目標位置を幅0のポータルにする
	portals.push_back({ goal, goal });

	return StringPull(portals);
}

bool FunnelPathSmoother::FindSharedEdge(const NavMeshPolygon& from, const NavMeshPolygon& to, Portal& portal) const
{
	Vector3 shared[2];
	int count = 0;

	//両方のポリゴンが持つ頂点を探す
	for (const auto& vFrom : from.vertices)
	{
		for (const auto& vTo : to.vertices)
		{
			if ((vFrom - vTo).LengthSq() < kSameVertexDistance * kSameVertexDistance)
			{
				if (count < 2) shared[count] = vFrom;
				count++;
				break;
			}
		}
	}

	if (count < 2) return false;

	portal.right = shared[0];
	portal.left = shared[1];

	//進行方向に対して左右をそろえる
	if (TriArea2(from.center, portal.right, portal.left) > 0.0f)
	{
		std::swap(portal.left, portal.right);
	}

	return true;
}

std::vector<Vector3> FunnelPathSmoother::StringPull(const std::vector<Portal>& portals) const
{
	std::vector<Vector3> path;

	Vector3 apex = portals[0].left;
	Vector3 left = portals[0].left;
	Vector3 right = portals[0].right;
	int apexIndex = 0;
	int leftIndex = 0;
	int rightIndex = 0;

	path.push_back(apex);

	for (int i = 1; i < static_cast<int>(portals.size()); ++i)
	{
		const Vector3& portalLeft = portals[i].left;
		const Vector3& portalRight = portals[i].right;

		//右側を狭める
		if (TriArea2(apex, right, portalRight) <= 0.0f)
		{
			if (IsSamePos(apex, right) || TriArea2(apex, left, portalRight) > 0.0f)
			{
				right = portalRight;
				rightIndex = i;
			}
			else
			{
				//左側の点を曲がり角にする
				path.push_back(left);
				apex = left;
				apexIndex = leftIndex;
				left = apex;
				right = apex;
				leftIndex = apexIndex;
				rightIndex = apexIndex;
				i = apexIndex;
				continue;
			}
		}

		//左側を狭める
		if (TriArea2(apex, left, portalLeft) >= 0.0f)
		{
			if (IsSamePos(apex, left) || TriArea2(apex, right, portalLeft) < 0.0f)
			{
				left = portalLeft;
				leftIndex = i;
			}
			else
			{
				//右側の点を曲がり角にする
				path.push_back(right);
				apex = right;
				apexIndex = rightIndex;
				left = apex;
				right = apex;
				leftIndex = apexIndex;
				rightIndex = apexIndex;
				i = apexIndex;
				continue;
			}
		}
	}

	//目標位置を追加する
	const Vector3& goal = portals.back().left;
	if (!IsSamePos(path.back(), goal))
	{
		path.push_back(goal);
	}

	return path;
}

float FunnelPathSmoother::TriArea2(const Vector3& a, const Vector3& b, const Vector3& c) const
{
	float abx = b.x - a.x;
	float abz = b.z - a.z;
	float acx = c.x - a.x;
	float acz = c.z - a.z;
	return acx * abz - abx * acz;
}

bool FunnelPathSmoother::IsSamePos(const Vector3& a, const Vector3& b) const
{
	Vector3 diff = a - b;
	diff.y = 0.0f;
	return diff.LengthSq() < kSamePosDistance * kSamePosDistance;
}

const NavMeshPolygon* FunnelPathSmoother::FindPolygonById(int id, const std::vector<NavMeshPolygon>& polygons) const
{
	//すべてのポリゴンから探す
	for (const auto& poly : polygons)
	{
		if (poly.id == id) return &poly;
	}
	return nullptr;
}