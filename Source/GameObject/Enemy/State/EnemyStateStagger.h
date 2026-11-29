#pragma once
#include "EnemyStateBase.h"

class EnemyStateStagger :public EnemyStateBase
{
public:
    EnemyStateStagger(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateStagger() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};
