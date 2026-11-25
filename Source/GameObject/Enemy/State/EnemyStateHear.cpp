#include "EnemyStateHear.h"
#include "Enemy/EnemyBase.h"

EnemyStateHear::EnemyStateHear(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateHear::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//警戒に入ったら足を止めて様子をうかがう
	pEnemy->StopMove();
	pEnemy->ChangeAnimation(Animation::AnimationState::CautionIdle);
}

void EnemyStateHear::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//音が聞こえた位置へ向かう水平方向のベクトル
	const Vector3& target = pEnemy->GetBlackboard().heardPos;
	Vector3 dir = target - pEnemy->GetPos();
	dir.y = 0.0f;

	//プレイヤーの方向を向く
	pEnemy->UpdateRotate(Character::DirToYaw(dir));
}

void EnemyStateHear::Exit()
{
}
