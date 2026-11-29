#pragma once
#include "EnemyStateBase.h"

class EnemyStateParried :public EnemyStateBase
{
public:
    EnemyStateParried(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateParried() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    //‚Í‚¶‚©‚ê‚Ä‚©‚ç‚ÌŒo‰ßŽžŠÔ
    float time_ = 0.0f;
};