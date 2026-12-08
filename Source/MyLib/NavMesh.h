#pragma once
#include "NavMeshPolygon.h"
#include <vector>

//ステージのポリゴンから作るナビメッシュ
class NavMesh
{
public:
	NavMesh();
	~NavMesh();

	/// <summary>
	/// ナビメッシュの作成
	/// </summary>
	/// <param name="stageHandle">ステージのモデルハンドル</param>
	void Build(int stageHandle);

	/// <summary>
	/// ナビメッシュのデバッグ描画
	/// </summary>
	void Draw(int highlightId = -1)const;

	/// <summary>
	/// ナビメッシュのポリゴンの配列の取得
	/// </summary>
	/// <returns>ナビメッシュのポリゴンの配列</returns>
	const std::vector<NavMeshPolygon>& GetPolygons()const { return polygons_; }

	/// <summary>
	/// 指定した座標が乗っているポリゴンのIdを取得する
	/// </summary>
	/// <returns>ポリゴンのId。どのポリゴンにも乗っていなければ -1</returns>
	int FindPolygonId(const Vector3& pos) const;

	/// <summary>
	/// 範囲内(XZ)に重心があるポリゴンを通れなくする
	/// </summary>
	/// <param name="min">範囲の最小の角</param>
	/// <param name="max">範囲の最大の角</param>
	void BlockArea(const Vector3& min, const Vector3& max);

private:
	/// <summary>
	/// ナビメッシュのポリゴンの同士の隣りあっている関係性を作成する
	/// </summary>
	void BuildNeighbors();

	/// <summary>
	/// XZ平面で点が三角形の内側にあるか
	/// </summary>
	/// <param name="p"></param>
	/// <param name="a"></param>
	/// <param name="b"></param>
	/// <param name="c"></param>
	/// <returns></returns>
	bool IsInsideTriangleXZ(const Vector3& p, const Vector3& a, const Vector3& b, const Vector3& c)const;

	//ナビメッシュのポリゴンの配列
	std::vector<NavMeshPolygon> polygons_;
};
