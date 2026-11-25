#pragma once
#include "PlayerStateBase.h"

class PlayerStateZombieIdle :public PlayerStateBase
{
public:
    PlayerStateZombieIdle(std::weak_ptr<Player> pPlayer);
    ~PlayerStateZombieIdle() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};

