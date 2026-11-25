#pragma once
#include "PlayerStateBase.h"
class PlayerStateZombieWalk :public PlayerStateBase
{
public:
    PlayerStateZombieWalk(std::weak_ptr<Player> pPlayer);
    ~PlayerStateZombieWalk() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};
