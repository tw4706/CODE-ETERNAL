#pragma once
#include "PlayerStateBase.h"
class PlayerStateShoot :public PlayerStateBase
{
public:
    PlayerStateShoot(std::weak_ptr<Player> pPlayer);
    ~PlayerStateShoot() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};

