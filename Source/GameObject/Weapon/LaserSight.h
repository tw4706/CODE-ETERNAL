#pragma once
#include "Vector3.h"

/// <summary>
/// 銃のレーザーサイト(線は板ポリゴン、先端の点はエフェクト)
/// </summary>
class LaserSight
{
public:
	LaserSight();
	~LaserSight();

	//コピーを禁止
	LaserSight(const LaserSight&) = delete;
	LaserSight& operator=(const LaserSight&) = delete;

	/// <summary>
	/// 画像とエフェクトの読み込み
	/// </summary>
	void Init();

	/// <summary>
	/// レーザーの位置と向きの更新(止まっていれば再生する)
	/// </summary>
	/// <param name="start">銃口の位置</param>
	/// <param name="end">レーザーの先端の位置</param>
	/// <param name="isHit">何かに当たっているか(当たっているときだけ先端の点を出す)</param>
	/// <param name="cameraPos">カメラの位置(レーザーの面をカメラに向ける)</param>
	void Update(const Vector3& start, const Vector3& end, bool isHit, const Vector3& cameraPos);

	/// <summary>
	/// レーザーの線の描画
	/// </summary>
	void Draw() const;

	/// <summary>
	/// レーザーを止める
	/// </summary>
	void Stop();

private:
	//線の画像
	int beamGraph_ = -1;

	//先端の点のエフェクトハンドル
	int dotH_ = -1;

	//再生中の先端の点のハンドル
	int dotPlayH_ = -1;

	//線を出しているか
	bool isActive_ = false;

	//線の始点と終点、カメラの位置
	Vector3 start_;
	Vector3 end_;
	Vector3 cameraPos_;
};
