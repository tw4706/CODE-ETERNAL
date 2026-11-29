#pragma once
#include "EnemyStateBase.h"

class EnemyStateBite :public EnemyStateBase
{
public:
    EnemyStateBite(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateBite() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};
