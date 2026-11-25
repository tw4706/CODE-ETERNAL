#pragma once
#include "Vector3.h"
#include <vector>

//ナビメッシュを構成する三角形ポリゴン
struct NavMeshPolygon
{
	//ポリゴンのId
	int id = -1;

	//三角形の頂点
	Vector3 vertices[3];

	//重心
	Vector3 center;

	//法線
	Vector3 normal;

	//隣接しているポリゴンのId一覧
	std::vector<int> nearPolygonIds;

	//通れなくなっているか
	bool isBlocked = false;
};

