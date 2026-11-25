#pragma once
#include "PlayerStateBase.h"

/// <summary>
/// ダウンした敵へのフィニッシュ
/// 走り寄る→ボタン連打で何度も斬りつける→最後に大きな一撃
/// </summary>
class PlayerStateFinish :public PlayerStateBase
{
public:
    PlayerStateFinish(std::weak_ptr<Player> pPlayer);
    ~PlayerStateFinish() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    /// <summary>
    /// 走り寄りの更新
    /// </summary>
    void UpdateRunToTarget();

    /// <summary>
    /// 連続斬りの更新
    /// </summary>
    void UpdateCombo();

    /// <summary>
    /// 最後の一撃の更新
    /// </summary>
    void UpdateFinishAttack();

    /// <summary>
    /// 走り寄りをやめて連続斬りを始める
    /// </summary>
    void StartCombo();

    /// <summary>
    /// 連続斬りの1回分を始める
    /// </summary>
    void StartStrike();

    /// <summary>
    /// 最後の一撃を始める
    /// </summary>
    void StartFinishAttack();

    //今の段階
    enum class Phase
    {
        Approach,   //走り寄り
        Combo,      //連続斬り
        Finish      //最後の一撃
    };
    Phase phase_ = Phase::Approach;

    //走り寄りを始めてからの時間
    float approachTime_ = 0.0f;

    //最後の一撃を始めてからの時間
    float attackTimer_ = 0.0f;

    //最後の一撃が当たったことを伝えたかどうか
    bool isHitNotified_ = false;

    //連続斬りで当てた回数
    int strikeCount_ = 0;

    //今の1回が当たったかどうか
    bool isStrikeHit_ = false;

    //次の1回の入力があるかどうか
    bool isNextQueued_ = false;

    //連打の表示に渡す押した回数
    int mashPressCount_ = 0;
};
