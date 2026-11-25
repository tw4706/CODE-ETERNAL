#include "EnemyStateParried.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"

EnemyStateParried::EnemyStateParried(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateParried::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Parried);

	//速度をリセットしてその場で止まる
	pEnemy->StopMove();

	time_ = 0.0f;
}

void EnemyStateParried::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	time_ += GameTime::GetDeltaTime();

	//はじかれのアニメーションが終わるか、最大の時間がたったら終了を通知
	if (pEnemy->IsAnimationEnd() || time_ >= pEnemy->GetParriedMaxTime())
	{
		pEnemy->OnParriedEnd();
	}
}

void EnemyStateParried::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//被弾などで途中で抜けたときもはじかれを終わらせる
	pEnemy->OnParriedEnd();
}