#include "NavMesh.h"
#include "DebugRenderer.h"
#include <DxLib.h>
#include <algorithm>

namespace
{
	//法線のY座標の向き(閾値)
	constexpr float kPolygonNomarlYDir = 0.99f;

	//同じ点とみなす距離
	constexpr float kPointDistanceThreshold = 5.0f;

	//始点を床から浮かせる高さ
	constexpr float kCheckStartOffset = 5.0f;

	//上に調べる高さ
	constexpr float kCheckHeight = 1000.0f;

	//XZ平面での2Dの外積
	//点pが辺a→bのどちら側にあるかを符号で返す
	float CrossXZ(const Vector3& a, const Vector3& b, const Vector3& p)
	{
		//辺のベクトル
		Vector3 edge = a - b;

		//点へのベクトル
		Vector3 toPoint = a - p;

		//2Dの外積
		return edge.x * toPoint.z - edge.z * toPoint.x;
	}
}

NavMesh::NavMesh()
{
}

NavMesh::~NavMesh()
{
}

void NavMesh::Build(int stageHandle)
{
	int frame = MV1SearchFrame(stageHandle, L"NavMesh_Walkable");

	if (frame < 0)frame = -1;

	//参照用のメッシュのセットアップ
	MV1SetupReferenceMesh(stageHandle, frame, true, 0, -1);

	//参照用のメッシュの取得
	MV1_REF_POLYGONLIST refMesh = MV1GetReferenceMesh(stageHandle, frame, true, 0, -1);

	//ナビメッシュのポリゴンの配列をクリア
	polygons_.clear();

	//ナビメッシュのポリゴンの配列の容量を確保
	polygons_.reserve(refMesh.PolygonNum);

	//取得したメッシュのポリゴン
	for (int i = 0; i < refMesh.PolygonNum; ++i)
	{
		//ナビメッシュの参照用ポリゴン
		NavMeshPolygon polygon;

		//3頂点の座標をコピーする
		for (int j = 0; j < 3; ++j)
		{
			//頂点の座標を取ってくる
			int vertexIndex = refMesh.Polygons[i].VIndex[j];
			polygon.vertices[j] = refMesh.Vertexs[vertexIndex].Position;
		}

		//重心の計算
		polygon.center = (polygon.vertices[0] + polygon.vertices[1] + polygon.vertices[2]) / 3.0f;

		//法線の計算
		//頂点0～頂点1のベクトル
		Vector3 edge1 = polygon.vertices[0] - polygon.vertices[1];

		//頂点0～頂点2のベクトル
		Vector3 edge2 = polygon.vertices[0] - polygon.vertices[2];

		//2本に垂直なベクトルを求めて、長さを1にする
		polygon.normal = edge1.Cross(edge2).Normalize();

		//Yの法線の向きが一定以上でないとpush_backしない
		if (polygon.normal.y < kPolygonNomarlYDir)continue;

		VECTOR start = VGet(polygon.center.x, polygon.center.y + kCheckStartOffset, polygon.center.z);
		VECTOR end = VGet(polygon.center.x, polygon.center.y + kCheckHeight, polygon.center.z);

		MV1_COLL_RESULT_POLY hit = MV1CollCheck_Line(stageHandle, -1, start, end);

		if (hit.HitFlag)continue;

		//ポリゴンのIDを設定
		polygon.id = static_cast<int>(polygons_.size());

		//作成したポリゴンをNavMeshの末尾に追加
		polygons_.push_back(polygon);
	}

	//参照用のメッシュの解放
	MV1TerminateReferenceMesh(stageHandle, frame, true, 0, -1);

	//ポリゴンの隣接関係の呼び出し
	BuildNeighbors();
}

int NavMesh::FindPolygonId(const Vector3& pos) const
{
	int bestId = -1;
	float bestDiff = FLT_MAX;

	for (const auto& polygon : polygons_)
	{
		//条件に合わないものは飛ばす
		if (polygon.isBlocked) continue;
		if (!IsInsideTriangleXZ(pos, polygon.vertices[0], polygon.vertices[1], polygon.vertices[2])) continue;

		float  diff = fabsf(pos.y - polygon.center.y);
		if (diff < bestDiff)
		{
			bestDiff = diff;
			bestId = polygon.id;
		}
	}
	return bestId;
}

void NavMesh::BlockArea(const Vector3& min, const Vector3& max)
{
	//範囲内のポリゴンに印を付ける
	for (auto& polygon : polygons_)
	{
		const Vector3& center = polygon.center;
		if (center.x < min.x || center.x > max.x || center.z < min.z || center.z > max.z) continue;

		polygon.isBlocked = true;
	}

	//印の付いたポリゴンとのつながりを切る
	for (auto& polygon : polygons_)
	{
		if (polygon.isBlocked)
		{
			polygon.nearPolygonIds.clear();
			continue;
		}

		auto& ids = polygon.nearPolygonIds;
		ids.erase(std::remove_if(ids.begin(), ids.end(),
			[this](int id) { return polygons_[id].isBlocked; }), ids.end());
	}
}

void NavMesh::BuildNeighbors()
{
	//ナビメッシュポリゴン数の取得
	int polygonNum = static_cast<int>(polygons_.size());

	for (int i = 0; i < polygonNum; i++)
	{
		for (int j = i + 1; j < polygonNum; j++)
		{
			//共有している長点数
			int sharedVertex = 0;
			for (int indexA = 0; indexA < 3; indexA++)
			{
				for (int indexB = 0; indexB < 3; indexB++)
				{
					//頂点の差分ベクトル
					Vector3 diff = polygons_[i].vertices[indexA] - polygons_[j].vertices[indexB];

					//差分ベクトルの2乗が閾値の2乗より小さいなら共有している頂点を増やす
					if (diff.LengthSq() < kPointDistanceThreshold * kPointDistanceThreshold)
					{
						sharedVertex++;
					}
				}
			}

			//共有している頂点数が2個なら
			//隣り合っている
			if (sharedVertex == 2)
			{
				//隣り合っている場合は隣り合うリストに登録する
				polygons_[i].nearPolygonIds.push_back(polygons_[j].id);
				polygons_[j].nearPolygonIds.push_back(polygons_[i].id);
			}
		}
	}
}

bool NavMesh::IsInsideTriangleXZ(const Vector3& p, const Vector3& a, const Vector3& b, const Vector3& c)const
{
	float cross1 = CrossXZ(a, b, p);
	float cross2 = CrossXZ(b, c, p);
	float cross3 = CrossXZ(c, a, p);

	//全部0以上 または 全部0以下 なら内側
	bool allPlus = (cross1 >= 0.0f) && (cross2 >= 0.0f) && (cross3 >= 0.0f);
	bool allMinus = (cross1 <= 0.0f) && (cross2 <= 0.0f) && (cross3 <= 0.0f);
	return allPlus || allMinus;
}

void NavMesh::Draw(int highlightId)const
{
	//ナビメッシュのデバッグ描画(窓口に頼んで、まとめて描いてもらう)
	DebugRenderer& debug = DebugRenderer::GetInstance();
	for (const auto& polygon : polygons_)
	{
		//強調表示するポリゴンなら黄色、それ以外は緑
		unsigned int color = (polygon.id == highlightId) ? GetColor(255, 255, 0) : GetColor(0, 255, 0);

		//通れないポリゴンは赤
		if (polygon.isBlocked) color = GetColor(255, 0, 0);

		//ポリゴンの三角形の各辺の描画
		debug.Line(polygon.vertices[0], polygon.vertices[1], color, DebugCategory::NavMesh);
		debug.Line(polygon.vertices[1], polygon.vertices[2], color, DebugCategory::NavMesh);
		debug.Line(polygon.vertices[2], polygon.vertices[0], color, DebugCategory::NavMesh);

		//隣接線の描画
		for (const auto& nearId : polygon.nearPolygonIds)
		{
			debug.Line(polygon.center, polygons_[nearId].center, GetColor(0, 255, 255), DebugCategory::NavMesh);
		}
	}

	//hilightIdが入っていれば
	if (highlightId != -1)
	{
		const auto& target = polygons_[highlightId];

		debug.Line(target.vertices[0], target.vertices[1], GetColor(255, 0, 255), DebugCategory::NavMesh);
		debug.Line(target.vertices[1], target.vertices[2], GetColor(255, 0, 255), DebugCategory::NavMesh);
		debug.Line(target.vertices[2], target.vertices[0], GetColor(255, 0, 255), DebugCategory::NavMesh);
	}
}
