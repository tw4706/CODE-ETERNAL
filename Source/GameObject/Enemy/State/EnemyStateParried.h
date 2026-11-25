#pragma once
#include "EnemyStateBase.h"

/// <summary>
/// はじかれ状態(攻撃をパリィされたとき)
/// はじかれのアニメーションが終わるまでその場で止まる
/// </summary>
class EnemyStateParried :public EnemyStateBase
{
public:
    EnemyStateParried(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateParried() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    //はじかれてからの経過時間
    float time_ = 0.0f;
};