#pragma once
#include "EnemyStateBase.h"
class BossStateFinish :public EnemyStateBase
{
public:
    BossStateFinish(std::weak_ptr<EnemyBase> pEnemy);
    ~BossStateFinish() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};

