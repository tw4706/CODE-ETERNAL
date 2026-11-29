#pragma once
#include "Vector3.h"
#include "FontHandle.h"
#include <memory>
#include <vector>

class Stage;
class EnemyBase;
struct StageData;
class Goal
{
public:
	void Init(const StageData& stageData, const Stage& stage);

	/// <summary>
	/// ゴールを守る敵を覚えておく
	/// </summary>
	/// <param name="pEnemy">ゴールを守る敵</param>
	void AddGuard(const std::shared_ptr<EnemyBase>& pEnemy);

	/// <summary>
	/// プレイヤーがゴールの範囲に入っているか
	/// </summary>
	/// <param name="playerPos">プレイヤーの位置</param>
	bool IsReached(const Vector3& playerPos) const;

	/// <summary>
	/// ゴールを守る敵がまだ残っているか
	/// </summary>
	bool IsGuarded() const;

	/// <summary>
	/// ゴールのあるステージかどうか
	/// </summary>
	bool IsEnabled() const { return isEnabled_; }

	/// <summary>
	/// ゴールの位置
	/// </summary>
	const Vector3& GetPos() const { return pos_; }

	/// <summary>
	/// ゴールの目印を描く
	/// </summary>
	void Draw() const;

	/// <summary>
	/// ゴールの方向を示す目印を画面に描く(壁越しでも見える。画面の外にあるときは画面の端に寄せて矢印で示す)
	/// HUDと同じく、3Dの描画が終わってから呼ぶ
	/// </summary>
	/// <param name="playerPos">プレイヤーの位置(近づいたら目印を消すのに使う)</param>
	void DrawMarker(const Vector3& playerPos) const;

private:
	//ゴールのあるステージかどうか
	bool isEnabled_ = false;

	//ゴールの位置
	Vector3 pos_{ 0.0f,0.0f,0.0f };

	//ゴールに着いたことにする距離
	float radius_ = 0.0f;

	//ゴールを守る敵
	std::vector<std::weak_ptr<EnemyBase>> guards_;

	//目印の距離の文字のフォント
	FontHandle markerFont_;
};
