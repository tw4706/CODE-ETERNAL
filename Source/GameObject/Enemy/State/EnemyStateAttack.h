#pragma once
#include "EnemyStateBase.h"
class EnemyStateAttack :public EnemyStateBase
{
public:
    EnemyStateAttack(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateAttack() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};

