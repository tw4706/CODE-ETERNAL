#pragma once
#include "PlayerStateBase.h"

/// <summary>
/// 被弾してのけぞるステート(のけぞっている間は無敵)
/// </summary>
class PlayerStateDamage :public PlayerStateBase
{
public:
    PlayerStateDamage(std::weak_ptr<Player> pPlayer);
    ~PlayerStateDamage() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};
