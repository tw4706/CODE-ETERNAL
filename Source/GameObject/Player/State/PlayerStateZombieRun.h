#pragma once
#include "PlayerStateBase.h"
class PlayerStateZombieRun :public PlayerStateBase
{
public:
    PlayerStateZombieRun(std::weak_ptr<Player> pPlayer);
    ~PlayerStateZombieRun() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};

