#include "EnemyStateWait.h"
#include "Enemy/EnemyBase.h"

EnemyStateWait::EnemyStateWait(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateWait::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Idle);

	//‚»‚Ìê‚ÅŽ~‚Ü‚é
	pEnemy->StopMove();
}

void EnemyStateWait::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//Ž~‚Ü‚Á‚½‚Ü‚ÜAƒvƒŒƒCƒ„[‚Ì•û‚Ö­‚µ‚¸‚ÂŒü‚«‚ð‡‚í‚¹‚é
	pEnemy->StopMove();
	pEnemy->RotateToPlayer(false);
}

void EnemyStateWait::Exit()
{
}
