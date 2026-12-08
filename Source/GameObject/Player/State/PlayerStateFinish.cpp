#include "PlayerStateFinish.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"
#include "Input.h"
#include "SoundManager.h"

namespace
{
	//フィニッシュ攻撃のヒット時間
	constexpr float kFinishHitTime = 1.0f;

	//フィニッシュ攻撃の長さ
	constexpr float kFinishAttackTime = 1.97f;

	//フィニッシュ攻撃のヒットストップの時間
	constexpr float kFinishHitStopTime = 0.1f;

	//フィニッシュ攻撃が当たった後のスローの倍率
	constexpr float kFinishSlowScale = 0.25f;

	//フィニッシュ攻撃が当たった後のスローの時間(実時間の秒)
	constexpr float kFinishSlowTime = 0.5f;

	//最後の一撃の前に斬りつける回数
	constexpr int kComboStrikeNum = 5;

	//連打の表示に出す言葉
	const wchar_t* const kMashLabel = L"連打で斬りつけろ";

	//当たってから次の1回へつなげられるまでのフレーム
	constexpr float kComboChainDelayFrame = 4.0f;

	//連続斬りが当たったときのヒットストップ
	constexpr float kStrikeHitStopTime = 0.04f;

	//連続斬りが当たったときの揺れ
	constexpr float kStrikeShakeTime = 0.12f;
	constexpr float kStrikeShakePower = 1.5f;

	//連続斬りのカメラを寄せ切るまでの時間
	constexpr float kComboCameraTime = 3.0f;
}

PlayerStateFinish::PlayerStateFinish(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateFinish::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//フィニッシュの開始
	pPlayer->StartFinish();

	//走り寄るアニメーションに遷移
	pPlayer->ChangeAnimation(Animation::AnimationState::KickApproach);
	phase_ = Phase::Approach;
	approachTime_ = 0.0f;

	//走り寄りから最後の一撃まで、相手は起き上がらない
	if (auto pTarget = pPlayer->GetFinishTarget())
	{
		pTarget->OnFinishApproach();
	}
}

void PlayerStateFinish::Update()
{
	switch (phase_)
	{
	case Phase::Approach:	UpdateRunToTarget();	break;
	case Phase::Combo:		UpdateCombo();			break;
	case Phase::Finish:		UpdateFinishAttack();	break;
	}
}

void PlayerStateFinish::Exit()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//途中で抜けたときもフィニッシュを終わらせる
	pPlayer->EndFinish();
	pPlayer->ClearMashPrompt();
	pPlayer->SetIsDisplayPistol(true);

	//最後の一撃まで行かなかったら、相手のダウンを続きから進める
	if (!isHitNotified_)
	{
		if (auto pTarget = pPlayer->GetFinishTarget())
		{
			pTarget->OnCancelFinishApproach();
		}
	}

	//最後の1回は撃破のカメラへつなぐので戻さない
	auto pTarget = pPlayer->GetFinishTarget();
	const bool isLastFinish = isHitNotified_ && pTarget && pTarget->IsLastFinish();
	if (isLastFinish) return;

	if (auto pCamera = pPlayer->GetCamera())
	{
		pCamera->EndEvent();
	}
}

void PlayerStateFinish::UpdateRunToTarget()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	approachTime_ += GameTime::GetDeltaTime();

	//走り寄っている間に相手が倒れたらやめる
	auto pTarget = pPlayer->GetFinishTarget();
	if (!pTarget || pTarget->IsDying())
	{
		ReturnState();
		return;
	}

	//十分近づいたか、時間切れなら斬りかかる
	const PlayerParam& param = pPlayer->GetParam();
	const bool isArrived = pPlayer->RunToTarget(pTarget->GetPos(), param.kickDistance);
	if (isArrived || approachTime_ >= param.kickMaxApproachTime)
	{
		StartCombo();
	}
}

void PlayerStateFinish::UpdateCombo()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	auto pTarget = pPlayer->GetFinishTarget();
	if (!pTarget || pTarget->IsDying())
	{
		ReturnState();
		return;
	}

	//連打を受け付ける
	if (Input::GetInstance().IsTriggered("kick"))
	{
		isNextQueued_ = true;
		mashPressCount_++;
	}

	//連打の表示を更新
	MashPrompt prompt;
	prompt.isActive = true;
	prompt.label = kMashLabel;
	prompt.pressCount = mashPressCount_;
	prompt.progress = static_cast<float>(strikeCount_) / kComboStrikeNum;
	pPlayer->SetMashPrompt(prompt);

	const float hitFrame = pPlayer->GetParam().knifeHitStartFrame;
	const float animTime = pPlayer->GetAnimTime();

	//刃が当たった瞬間
	if (!isStrikeHit_ && animTime >= hitFrame)
	{
		isStrikeHit_ = true;
		strikeCount_++;

		pTarget->OnFinishComboHit();
		pPlayer->PlayKnifeBlood(pTarget->GetNeckPos(), pTarget->GetPos() - pPlayer->GetPos(), pTarget->GetPos());
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::FinishStrike);

		GameTime::StartHitStop(kStrikeHitStopTime);
		if (auto pCamera = pPlayer->GetCamera())
		{
			pCamera->Shake(kStrikeShakeTime, kStrikeShakePower);
		}
	}

	//当たった後に入力があれば次へつなぐ
	if (isStrikeHit_ && isNextQueued_ && animTime >= hitFrame + kComboChainDelayFrame)
	{
		if (strikeCount_ >= kComboStrikeNum)
		{
			StartFinishAttack();
		}
		else
		{
			StartStrike();
		}
		return;
	}

	//連打が止まったら途中でやめる(ダウンが残っていればもう一度始められる)
	if (pPlayer->IsAnimationEnd())
	{
		ReturnState();
	}
}

void PlayerStateFinish::UpdateFinishAttack()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	attackTimer_ += GameTime::GetDeltaTime();

	if (!isHitNotified_ && attackTimer_ >= kFinishHitTime)
	{
		if (auto pTarget = pPlayer->GetFinishTarget())
		{
			pTarget->OnStartFinished();

			//斬った向きへ大きく血を出す
			const Vector3 dir = pTarget->GetPos() - pPlayer->GetPos();
			EffectManager::GetInstance().Play(EffectManager::EffectType::FinishBlood, pTarget->GetNeckPos(), Vector3(0.0f, atan2f(dir.x, dir.z), 0.0f));
			pPlayer->PlayBloodFloor(pTarget->GetPos(), dir);
		}
		isHitNotified_ = true;
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::FinishAttack);

		GameTime::StartHitStop(kFinishHitStopTime);

		//止まった後にスローで余韻を出す
		GameTime::StartSlow(kFinishSlowScale, kFinishSlowTime);
		if (auto pCamera = pPlayer->GetCamera())
		{
			pCamera->OnFinishHit(kFinishAttackTime - kFinishHitTime);
		}
	}

	//アニメーションが終わったら元の状態に戻る
	if (pPlayer->IsAnimationEnd())
	{
		ReturnState();
	}
}

void PlayerStateFinish::StartCombo()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	phase_ = Phase::Combo;
	strikeCount_ = 0;

	//相手の方を向いてその場で止まる
	pPlayer->StopMove();
	pPlayer->SetIsDisplayPistol(false);
	if (auto pTarget = pPlayer->GetFinishTarget())
	{
		pPlayer->FaceTarget(pTarget->GetPos());

		//肩越しの近いカメラで固定する
		if (auto pCamera = pPlayer->GetCamera())
		{
			pCamera->StartDownComboEvent(pTarget->GetNeckPos(), kComboCameraTime);
		}
	}

	StartStrike();
}

void PlayerStateFinish::StartStrike()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//左右の斬りを交互に出す
	pPlayer->ChangeAnimation(strikeCount_ % 2 == 0
		? Animation::AnimationState::KnifeAttack1
		: Animation::AnimationState::KnifeAttack2);

	isStrikeHit_ = false;
	isNextQueued_ = false;
}

void PlayerStateFinish::StartFinishAttack()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	phase_ = Phase::Finish;
	attackTimer_ = 0.0f;
	pPlayer->PlayVoice(SoundManager::VoiceType::Finish);

	//連打をやり切ったことを表示に伝える
	MashPrompt prompt;
	prompt.isSucceeded = true;
	prompt.label = kMashLabel;
	prompt.progress = 1.0f;
	pPlayer->SetMashPrompt(prompt);

	if (auto pTarget = pPlayer->GetFinishTarget())
	{
		pPlayer->FaceTarget(pTarget->GetPos());

		if (auto pCamera = pPlayer->GetCamera())
		{
			pCamera->StartFinishEvent(pTarget->GetNeckPos(), kFinishHitTime);
		}
	}

	//その場で止まって最後の一撃
	pPlayer->StopMove();
	pPlayer->ChangeAnimation(Animation::AnimationState::PlayerFinish);
}
