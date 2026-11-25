#pragma once
#include "EnemyStateBase.h"

class EnemyStateChase :public EnemyStateBase
{
public:
    EnemyStateChase(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateChase() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    //パスを作り出すタイマー
    float createPathTime_ = 0.0f;
};
