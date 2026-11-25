#include "EnemyStatePatrol.h"
#include "Enemy/EnemyBase.h"

namespace
{
	//目標にこれより近づいたら到着したとみなす距離
	constexpr float kArriveDistance = 20.0f;
}

EnemyStatePatrol::EnemyStatePatrol(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStatePatrol::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Walk);

	pEnemy->RequestPath(pEnemy->GetCurrentPatrolPoint());
}

void EnemyStatePatrol::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//巡回ポイント
	Vector3 patrolPoint = pEnemy->GetCurrentPatrolPoint();

	//移動の目標
	Vector3 moveTarget = pEnemy->IsPathFinished() ? patrolPoint : pEnemy->GetPathTarget();

	Vector3 diff = pEnemy->GetPos() - patrolPoint;
	diff.y = 0.0f;

	//到達した距離より小さい場合
	if (diff.Length() < kArriveDistance)
	{
		//巡回ポイントが1つだけの敵は、その場で立って見張る
		if (pEnemy->GetPatrolPointNum() <= 1)
		{
			pEnemy->StopMove();
			pEnemy->ChangeAnimation(Animation::AnimationState::Idle);
			return;
		}

		//ポイントを進める
		pEnemy->NextPatrolPoint();

		//次の経路を計算
		pEnemy->RequestPath(pEnemy->GetCurrentPatrolPoint());

		return;
	}

	//次の目標に移動(見張りの位置から離れていたら歩いて戻る)
	pEnemy->ChangeAnimation(Animation::AnimationState::Walk);
	pEnemy->MoveToTarget(moveTarget);
}

void EnemyStatePatrol::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//別の状態に移ったときに滑り続けないよう止めておく
	pEnemy->StopMove();
}
