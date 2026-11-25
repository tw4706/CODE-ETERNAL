#pragma once
#include "EnemyStateBase.h"
class EnemyStateHear :public EnemyStateBase
{
public:
    EnemyStateHear(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateHear() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};

