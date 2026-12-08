#pragma once
#include "EnemyStateBase.h"

/// <summary>
/// ボスがプレイヤーと反対へ跳んで距離を取る状態
/// </summary>
class BossStateBackJump :public EnemyStateBase
{
public:
    BossStateBackJump(std::weak_ptr<EnemyBase> pEnemy);
    ~BossStateBackJump() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    //段階
    enum class Phase
    {
        Jump,   //跳んでいる
        Land,   //着地
        End     //終わり
    };

    //今の段階
    Phase phase_ = Phase::Jump;

    //今の段階の経過時間
    float timer_ = 0.0f;
};
