#include "BossStateGetUp.h"
#include "Enemy/EnemyBase.h"
#include "Enemy/Oppressor.h"

BossStateGetUp::BossStateGetUp(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void BossStateGetUp::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::GetUp);

	//動きを停止
	pEnemy->StopMove();
}

void BossStateGetUp::Update()
{
	//ボスの関数を呼ぶのでOppressorに変換
	auto pEnemy = std::dynamic_pointer_cast<Oppressor>(pEnemy_.lock());
	if (!pEnemy) return;

	//アニメーションが終了したらボスに通知
	if (pEnemy->IsAnimationEnd())
	{
		pEnemy->OnEndGetUp();
	}
}

void BossStateGetUp::Exit()
{
}
