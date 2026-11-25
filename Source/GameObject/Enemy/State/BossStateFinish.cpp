#include "BossStateFinish.h"
#include "Enemy/EnemyBase.h"
#include "Enemy/Oppressor.h"

BossStateFinish::BossStateFinish(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void BossStateFinish::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::DownHit);

	//連続斬りで同じアニメーションを再生中のことがあるので頭から再生する
	pEnemy->SetAnimationProgress(0.0f);

	//動きを停止
	pEnemy->StopMove();
}

void BossStateFinish::Update()
{
	//ボスの関数を呼ぶのでOppressorに変換
	auto pEnemy = std::dynamic_pointer_cast<Oppressor>(pEnemy_.lock());
	if (!pEnemy) return;

	//プレイヤーの方へ向き直る
	pEnemy->RotateToPlayer(false);

	//アニメーションが終了したらボスに通知
	if (pEnemy->IsAnimationEnd())
	{
		pEnemy->OnEndFinished();
	}
}

void BossStateFinish::Exit()
{
}