#pragma once
#include "EnemyStateBase.h"
#include "Vector3.h"

/// <summary>
/// ボスがプレイヤーの周りを左右に回りながら様子をうかがう状態
/// </summary>
class BossStateStalk :public EnemyStateBase
{
public:
    BossStateStalk(std::weak_ptr<EnemyBase> pEnemy);
    ~BossStateStalk() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    /// <summary>
    /// 回る向きを反対にする
    /// </summary>
    void FlipSide();

private:
    //回る向き(1:左回り -1:右回り)
    float side_ = 1.0f;

    //今の向きで回っている時間
    float sideTime_ = 0.0f;

    //引っかかり判定用の時間
    float stuckCheckTime_ = 0.0f;

    //引っかかり判定を始めたときの位置
    Vector3 stuckCheckPos_;
};
