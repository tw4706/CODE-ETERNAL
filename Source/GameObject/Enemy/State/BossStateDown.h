#pragma once
#include "EnemyStateBase.h"
class BossStateDown :public EnemyStateBase
{
public:
    BossStateDown(std::weak_ptr<EnemyBase> pEnemy);
    ~BossStateDown() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:

    //ダウンのタイマー
    float downTimer_ = 0.0f;

    //次に傷から血を噴き出すまでの時間
    float bloodTimer_ = 0.0f;
};

