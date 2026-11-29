#include "EnemyStateThrust.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"
#include "EffectManager.h"
#include "SoundManager.h"

namespace
{
	//溜め中にプレイヤーへ向きを合わせ続ける時間
	constexpr float kTrackTime = 0.5f;

	//突進の速さ
	constexpr float kThrustSpeed = 250.0f;
}

EnemyStateThrust::EnemyStateThrust(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateThrust::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	phase_ = AttackPhase::Charge;
	chargeTime_ = 0.0f;

	pEnemy->ChangeAnimation(Animation::AnimationState::Charge);

	//溜めの始めにプレイヤーの方を向く
	pEnemy->RotateToPlayer(true);

	//攻撃中のロックだけ始める
	pEnemy->StartAttackLock();

	//速度をリセットして完全に停止
	pEnemy->StopMove();

	EffectManager::GetInstance().Play(EffectManager::EffectType::AttackWarning, pEnemy->GetHeadPos());
	SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::YariCharge, pEnemy->GetHeadPos());
}

void EnemyStateThrust::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	switch (phase_)
	{
	case AttackPhase::Charge:
		//決めた時間まではプレイヤーに向きを合わせ、その後は固定する
		chargeTime_ += GameTime::GetDeltaTime();
		if (chargeTime_ < kTrackTime)
		{
			pEnemy->RotateToPlayer(false);
		}

		if (pEnemy->IsAnimationEnd())
		{
			ChangePhase(AttackPhase::Thrust);
		}
		break;

	case AttackPhase::Thrust:
		//向いている方向へ突進する
		pEnemy->MoveForward(kThrustSpeed);

		if (pEnemy->IsAnimationEnd())
		{
			ChangePhase(AttackPhase::Stiffness);
		}
		break;

	case AttackPhase::Stiffness:
		if (pEnemy->IsAnimationEnd())
		{
			ChangePhase(AttackPhase::Recover);
		}
		break;

	case AttackPhase::Recover:
		//戻りが終わったら攻撃終了を通知
		if (pEnemy->IsAnimationEnd())
		{
			pEnemy->OnAttackEnd();
		}
		break;
	}
}

void EnemyStateThrust::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//突進中に中断されたときに滑り続けないよう止める
	pEnemy->StopMove();

	//被弾などで攻撃が途中で中断されたときも攻撃を終了させる
	pEnemy->OnAttackEnd();
}

void EnemyStateThrust::ChangePhase(AttackPhase nextPhase)
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	phase_ = nextPhase;

	switch (nextPhase)
	{
	case AttackPhase::Charge:
		pEnemy->ChangeAnimation(Animation::AnimationState::Charge);
		break;

	case AttackPhase::Thrust:
		pEnemy->ChangeAnimation(Animation::AnimationState::Thrust);
		SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::YariThrust, pEnemy->GetHeadPos());

		//攻撃判定を出せるようにする(出るのはヒットフレームの間だけ)
		pEnemy->StartAttack();
		break;

	case AttackPhase::Stiffness:
		pEnemy->ChangeAnimation(Animation::AnimationState::Stiffness);

		//攻撃判定を消して止まる
		pEnemy->EndAttack();
		pEnemy->StopMove();
		break;

	case AttackPhase::Recover:
		pEnemy->ChangeAnimation(Animation::AnimationState::Recover);
		break;
	}
}
