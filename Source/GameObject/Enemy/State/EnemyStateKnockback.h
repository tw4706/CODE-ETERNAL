#pragma once
#include "EnemyStateBase.h"

/// <summary>
/// ノックバック状態(掴みをナイフで振りほどかれたとき)
/// 振り払われのアニメーション中に後ろへ滑る
/// </summary>
class EnemyStateKnockback :public EnemyStateBase
{
public:
    EnemyStateKnockback(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateKnockback() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    //経過時間
    float time_ = 0.0f;

    //吹っ飛びの初速
    float flySpeed_ = 0.0f;

    //起き上がり中かどうか
    bool isGettingUp_ = false;
};
