#pragma once
#include "EnemyStateBase.h"

/// <summary>
/// 攻撃範囲に入っているが、攻撃権がもらえない(または個別のクールタイム中の)ときに
/// その場で止まってプレイヤーの方を向いて待つ状態
/// </summary>
class EnemyStateWait :public EnemyStateBase
{
public:
	EnemyStateWait(std::weak_ptr<EnemyBase> pEnemy);
	~EnemyStateWait() = default;

	void Enter()  override;
	void Update() override;
	void Exit()   override;
};
