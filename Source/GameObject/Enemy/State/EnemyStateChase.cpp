#include "EnemyStateChase.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"
#include <cmath>

namespace
{
	//目標にこれより近づいたら到着したとみなす距離
	constexpr float kArriveDistance = 10.0f;

	//経路を作り直す間隔
	constexpr float kRePathInterval = 1.0f;
}

EnemyStateChase::EnemyStateChase(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateChase::Enter()
{
	createPathTime_ = 0.0f;

	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Walk);

	pEnemy->RequestPath(pEnemy->GetBlackboard().lastKnownPlayerPos);
}

void EnemyStateChase::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	createPathTime_ += GameTime::GetDeltaTime();

	//一定時間ごとに、最後に見た位置への経路を作り直す
	if (createPathTime_ >= kRePathInterval)
	{
		createPathTime_ = 0.0f;
		pEnemy->RequestPath(pEnemy->GetBlackboard().lastKnownPlayerPos);
	}

	//最後にプレイヤーを見た位置へ向かう水平方向のベクトル
	Vector3 target = pEnemy->IsPathFinished()? pEnemy->GetBlackboard().lastKnownPlayerPos: pEnemy->GetPathTarget();
	Vector3 dir = target - pEnemy->GetPos();
	dir.y = 0.0f;

	//目標位置に着いたら止まる
	if (dir.Length() < kArriveDistance)
	{
		pEnemy->StopMove();
		return;
	}

	//目標へ向かう
	pEnemy->MoveToTarget(target);
}

void EnemyStateChase::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//別の状態に移ったときに滑り続けないよう止めておく
	pEnemy->StopMove();
}
