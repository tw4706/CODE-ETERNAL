#include "EnemyStateIdle.h"
#include "Enemy/EnemyBase.h"

EnemyStateIdle::EnemyStateIdle(std::weak_ptr<EnemyBase> pEnemy):
	EnemyStateBase(pEnemy)
{
}

void EnemyStateIdle::Enter()
{
    auto pEnemy = pEnemy_.lock();
    if (!pEnemy) return;

    pEnemy->ChangeAnimation(Animation::AnimationState::Idle);

    //速度をリセットして完全に停止
    pEnemy->StopMove();
}

void EnemyStateIdle::Update()
{
    auto pEnemy = pEnemy_.lock();
    if (!pEnemy) return;
}

void EnemyStateIdle::Exit()
{
}
