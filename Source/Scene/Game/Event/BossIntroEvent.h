#pragma once
#include "Stage/StageData.h"
#include <memory>

class EnemyBase;
class PlayerCamera;
class BossIntroEvent
{
public:
	BossIntroEvent();
	~BossIntroEvent();

	void Init(std::shared_ptr<EnemyBase> pBoss, PlayerCamera& camera, const BossIntroData& data, const Vector3& playerPos,const Vector3& bossPos, bool useEventCamera = true);
	void Update();
	bool IsEnd() const { return phase_ == Phase::End; }

	/// <summary>
	/// イベントカメラに切り替えているか
	/// </summary>
	bool IsUsingEventCamera() const { return useEventCamera_; }

	/// <summary>
	/// ボスが飛び出したかどうか
	/// </summary>
	bool HasJumped() const { return phase_ != Phase::Appear; }

	/// <summary>
	/// ボスが着地したかどうか
	/// </summary>
	bool HasLanded() const { return phase_ != Phase::Appear && phase_ != Phase::Fall; }

private:

	enum class Phase
	{
		Appear,
		Fall,
		Land,
		Look,
		Leave,
		PullBack,
		End
	};

	/// <summary>
	/// 次のフェーズへ進める
	/// </summary>
	void ChangePhase(Phase next);

	/// <summary>
	/// ボスを水平な向きに向ける
	/// </summary>
	/// <param name="dir">向ける方向</param>
	void FaceTo(const Vector3& dir);

	//今のフェーズの経過時間
	float phaseTime_ = 0.0f;

	//ジャンプ速度
	float jumpSpeedY_ = 0.0f;

	//戻るジャンプの速度
	float leaveJumpSpeedY_ = 0.0f;

	//飛ぶ前の位置
	Vector3 startPos_ = Vector3{ 0.0f,0.0f,0.0f };

	//浮いている座標
	Vector3 landPos_ = Vector3{ 0.0f,0.0f,0.0f };

	//プレイヤーの座標
	Vector3 playerPos_ = Vector3{ 0.0f,0.0f,0.0f };

	//フェーズ
	Phase phase_ = Phase::End;

	//ボス
	std::shared_ptr<EnemyBase> pBoss_;

	//カメラ
	PlayerCamera* camera_ = nullptr;

	//イベントカメラに切り替えるか(falseなら通常のプレイヤーカメラのまま見せる)
	bool useEventCamera_ = true;

	//登場演出の設定
	BossIntroData data_;
};
