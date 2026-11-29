#include "BossStateClaw.h"
#include "Enemy/EnemyBase.h"
#include "Enemy/Oppressor.h"
#include "GameTime.h"
#include "EffectManager.h"
#include "SoundManager.h"

namespace
{
	//走る速度
	constexpr float kRunSpeed = 400.0f;

	//ひっかき攻撃の距離
	constexpr float kClawDistance = 200.0f;

	//走る時間の最大時間
	constexpr float kMaxRunTime = 2.0f;

	//投げのアニメーションで手を離すフレーム
	constexpr float kThrowReleaseFrame = 11.0f;
}

BossStateClaw::BossStateClaw(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void BossStateClaw::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Run);

	//攻撃中はロック状態にする
	pEnemy->StartAttackLock();
}

void BossStateClaw::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	switch (phase_)
	{
	case Phase::Run:
		runTime_ += GameTime::GetDeltaTime();
		pEnemy->RotateToPlayer(false);
		pEnemy->MoveForward(kRunSpeed);

		if (pEnemy->GetBlackboard().distanceToPlayer <= kClawDistance || runTime_ >= kMaxRunTime)
		{
			ChangePhase(Phase::Claw);
		}
		break;

	case Phase::Claw:
		//ひっかきが当たったら掴んで持ち上げる
		if (pEnemy->GetBlackboard().isGrabbing)
		{
			ChangePhase(Phase::Lift);
			return;
		}

		if (pEnemy->IsAnimationEnd())
		{
			pEnemy->OnAttackEnd();
		}
		break;

	case Phase::Lift:
		//持ち上げ切ったら投げへ
		if (pEnemy->IsAnimationEnd())
		{
			//デバッグで止めている間は投げない
			auto pBoss = std::dynamic_pointer_cast<Oppressor>(pEnemy);
			if (pBoss && pBoss->IsDebugHoldGrab()) break;

			ChangePhase(Phase::Throw);
		}
		break;

	case Phase::Throw:
		//振り下ろしたところで手を離す
		if (!isThrown_ && pEnemy->GetAnimTime() >= kThrowReleaseFrame)
		{
			isThrown_ = true;
			if (auto pBoss = std::dynamic_pointer_cast<Oppressor>(pEnemy)) pBoss->ThrowPlayer();
		}

		if (pEnemy->IsAnimationEnd())
		{
			pEnemy->OnAttackEnd();
		}
		break;
	}
}

void BossStateClaw::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//途中で抜けたときも掴んだままにしない
	if (auto pBoss = std::dynamic_pointer_cast<Oppressor>(pEnemy)) pBoss->ThrowPlayer();

	//動きを停止
	pEnemy->StopMove();

	//攻撃の終了
	pEnemy->OnAttackEnd();
}

void BossStateClaw::ChangePhase(Phase nextPhase)
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	phase_ = nextPhase;

	if (nextPhase == Phase::Claw)
	{
		pEnemy->StopMove();
		pEnemy->ChangeAnimation(Animation::AnimationState::ClawAttack);
		pEnemy->StartAttack();
		EffectManager::GetInstance().Play(EffectManager::EffectType::AttackWarning, pEnemy->GetHeadPos());
		SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::EnemyPrevAttack, pEnemy->GetHeadPos());
	}
	else if (nextPhase == Phase::Lift)
	{
		//掴んだら攻撃判定は消す
		pEnemy->EndAttack();
		pEnemy->ChangeAnimation(Animation::AnimationState::BossGrabLift);
	}
	else if (nextPhase == Phase::Throw)
	{
		pEnemy->ChangeAnimation(Animation::AnimationState::BossGrabThrow);
	}
}
