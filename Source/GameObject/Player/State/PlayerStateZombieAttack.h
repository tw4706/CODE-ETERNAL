#pragma once
#include "PlayerStateBase.h"
class PlayerStateZombieAttack :public PlayerStateBase
{
public:
    PlayerStateZombieAttack(std::weak_ptr<Player> pPlayer);
    ~PlayerStateZombieAttack() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};

