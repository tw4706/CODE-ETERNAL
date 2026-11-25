#pragma once
#include "PlayerStateBase.h"
#include "Vector3.h"

/// <summary>
/// ボスに投げ飛ばされた状態(飛ぶ→倒れる→起き上がる)
/// </summary>
class PlayerStateThrown :public PlayerStateBase
{
public:
    PlayerStateThrown(std::weak_ptr<Player> pPlayer, const Vector3& dir, int damage);
    ~PlayerStateThrown() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    //投げ飛ばされている段階
    enum class Phase
    {
        Fly,    //飛んでいる
        Down,   //倒れている
        GetUp   //起き上がり
    };

    //飛ばされる向き
    Vector3 dir_;

    //受けるダメージ
    int damage_ = 0;

    //今の段階
    Phase phase_ = Phase::Fly;

    //段階が変わってからの時間
    float timer_ = 0.0f;

    //飛ぶ前の位置
    Vector3 startPos_ = { 0.0f,0.0f,0.0f };
};
