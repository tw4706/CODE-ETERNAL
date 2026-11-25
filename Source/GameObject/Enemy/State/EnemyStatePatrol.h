#pragma once
#include "EnemyStateBase.h"
class EnemyStatePatrol :public EnemyStateBase
{
public:
    EnemyStatePatrol(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStatePatrol() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};

