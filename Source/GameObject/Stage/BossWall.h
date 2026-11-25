#pragma once
#include "Model.h"
#include "Vector3.h"

struct BossWallData;

/// <summary>
/// ボスが飛び出すときに壊す壁
/// </summary>
class BossWall
{
public:
	BossWall();
	~BossWall();

	//コピーを禁止
	BossWall(const BossWall&) = delete;
	BossWall& operator=(const BossWall&) = delete;

	/// <summary>
	/// 壊れる前と後のモデルの読み込み
	/// </summary>
	/// <param name="data">壁の設定</param>
	/// <param name="pos">置く位置</param>
	void Init(const BossWallData& data, const Vector3& pos);

	/// <summary>
	/// 描画
	/// </summary>
	void Draw();

	/// <summary>
	/// 壊れたあとのモデルにしてエフェクトを出す
	/// </summary>
	void Break();

	/// <summary>
	/// 壊れたかどうか
	/// </summary>
	bool IsBroken() const { return isBroken_; }

private:
	//壊れる前の壁のモデル
	Model model_;

	//壊れたあとの壁のモデル
	Model brokenModel_;

	//置く位置
	Vector3 pos_{ 0.0f,0.0f,0.0f };

	//壊れたかどうか
	bool isBroken_ = false;
};
