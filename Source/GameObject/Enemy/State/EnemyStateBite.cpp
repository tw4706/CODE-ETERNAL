#include "EnemyStateBite.h"
#include "Enemy/EnemyBase.h"
#include "SoundManager.h"

EnemyStateBite::EnemyStateBite(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateBite::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//噛みつきのアニメーション
	pEnemy->ChangeAnimation(Animation::AnimationState::Idle);

	//速度をリセットしてその場で止まる
	pEnemy->StopMove();

	SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::ZombieBite, pEnemy->GetHeadPos());
}

void EnemyStateBite::Update()
{
}

void EnemyStateBite::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//放した直後にまた掴まないように、攻撃のクールタイムを始める
	pEnemy->StartAttackCooldown();
}
