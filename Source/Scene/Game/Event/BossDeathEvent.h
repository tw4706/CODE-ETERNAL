#pragma once
#include <memory>

class Fade;
class EnemyBase;
class PlayerCamera;
class BossDeathEvent
{
public:
	BossDeathEvent();
	~BossDeathEvent();

	void Init(std::shared_ptr<EnemyBase> pBoss, Fade& fade, PlayerCamera& camera);
	void Update();
	bool IsEnd() const { return phase_ == Phase::End; }

	/// <summary>
	/// プレイヤーの描画を隠すかどうか
	/// </summary>
	/// <returns></returns>
	bool IsHidePlayer()const { return isHidePlayer_; }

private:

	enum class Phase
	{
		FadeOut,
		Play,
		Wait,
		End
	};

	//倒れ切ってからの時間
	float waitTime_ = 0.0f;

	//プレイヤーの描画を隠すかどうか
	bool isHidePlayer_ = false;

	//フェーズ
	Phase phase_ = Phase::End;

	//ボス
	std::shared_ptr<EnemyBase> pBoss_;

	//フェード
	Fade* pFade_ = nullptr;

	//カメラ
	PlayerCamera* camera_ = nullptr;
};

