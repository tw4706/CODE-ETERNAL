#include "EnemyStateDamage.h"
#include"Enemy/EnemyBase.h"

EnemyStateDamage::EnemyStateDamage(std::weak_ptr<EnemyBase> pEnemy):
	EnemyStateBase(pEnemy)
{
}

void EnemyStateDamage::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Damage);

	//速度をリセットしてその場で止まる
	pEnemy->StopMove();
}

void EnemyStateDamage::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//怯みのアニメーションが最後まで再生されたらダメージ終了を通知
	if (pEnemy->IsAnimationEnd())
	{
		pEnemy->OnDamageEnd();
	}
}

void EnemyStateDamage::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//死亡などで途中で抜けたときもダメージ状態を終わらせる
	pEnemy->OnDamageEnd();
}
