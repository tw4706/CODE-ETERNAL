#pragma once
#include "Stage/StageData.h"
#include "Enemy/EnemyParam.h"
#include "Vector3.h"
#include <memory>
#include <string>
#include <unordered_map>

class Stage;
class Physics;
class NavMesh;
class Player;
class Oppressor;
class Rubble;
class BossWall;
class BossIntroEvent;
class CollapseEvent
{
public:
	//BossWallをunique_ptrで持つので、BossWallの定義が見える.cppで定義する
	CollapseEvent();
	~CollapseEvent();

	void Init(const StageData& stageData, const Stage& stage,
		const std::unordered_map<std::string, EnemyParam>& enemyParams, Physics& physics);

	/// <summary>
	/// がれきに触れたか調べる
	/// </summary>
	void Update();

	/// <summary>
	/// このフレームで演出を始めるか
	/// </summary>
	bool IsTriggered() const { return isTriggered_; }

	/// <summary>
	/// 演出用のボス
	/// </summary>
	std::shared_ptr<Oppressor> GetOppressor() const { return pOppressor_; }

	/// <summary>
	/// 演出の設定
	/// </summary>
	const BossIntroData& GetIntroData() const { return introData_; }

	/// <summary>
	/// ボスの着地点
	/// </summary>
	const Vector3& GetLandPos() const { return landPos_; }

	/// <summary>
	/// 演出中の更新。ボスが跳んだら壁を壊し、着地したらがれきを出す
	/// </summary>
	/// <param name="introEvent">進行中の登場演出</param>
	/// <param name="navMesh">がれきでふさぐナビメッシュ</param>
	/// <param name="player">がれきの範囲にいたら外へ出す</param>
	void UpdateEvent(const BossIntroEvent& introEvent, NavMesh& navMesh, Player& player);

	void Draw() const;

	/// <summary>
	/// 演出用のボスの影をシャドウマップに書き込む
	/// </summary>
	void DrawShadow() const;

private:
	/// <summary>
	/// がれきを出してナビメッシュをふさぎ、プレイヤーを範囲の外へ出す
	/// </summary>
	void PlaceRubble(NavMesh& navMesh, Player& player);

	//がれき
	std::shared_ptr<Rubble> pRubble_;

	//ボスが壊す壁(ないステージはnullptr)
	std::unique_ptr<BossWall> pBossWall_;

	//壁を壊す演出用のボス
	std::shared_ptr<Oppressor> pOppressor_;

	//演出の設定
	BossIntroData introData_;

	//ボスの着地点
	Vector3 landPos_{ 0.0f,0.0f,0.0f };

	//がれきでふさぐ範囲
	Vector3 rubbleAreaMin_{ 0.0f,0.0f,0.0f };
	Vector3 rubbleAreaMax_{ 0.0f,0.0f,0.0f };

	//演出が始まったかどうか
	bool isStarted_ = false;

	//このフレームで演出を始めるか
	bool isTriggered_ = false;

	//がれきを出したかどうか
	bool isRubblePlaced_ = false;
};
