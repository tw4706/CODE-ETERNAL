#pragma once
#include "EnemyStateBase.h"
class BossStateGetUp :public EnemyStateBase
{
public:
    BossStateGetUp(std::weak_ptr<EnemyBase> pEnemy);
    ~BossStateGetUp() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};
