#include "EnemyStateStagger.h"
#include "Enemy/EnemyBase.h"

EnemyStateStagger::EnemyStateStagger(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateStagger::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Stagger);

	//速度をリセットしてその場で止まる
	pEnemy->StopMove();
}

void EnemyStateStagger::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//怯みのアニメーションが最後まで再生されたら怯み終了を通知
	if (pEnemy->IsAnimationEnd())
	{
		pEnemy->OnStaggerEnd();
	}
}

void EnemyStateStagger::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//死亡などで途中で抜けたときも怯みを終わらせる
	pEnemy->OnStaggerEnd();
}
