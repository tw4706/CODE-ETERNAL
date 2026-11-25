#pragma once
#include "EnemyStateBase.h"
class EnemyStateDamage :public EnemyStateBase
{
public:
    EnemyStateDamage(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateDamage() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};

