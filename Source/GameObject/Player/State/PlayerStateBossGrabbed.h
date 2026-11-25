#pragma once
#include "PlayerStateBase.h"

/// <summary>
/// ボスに掴まれて持ち上げられている状態
/// (投げるタイミングはボス側が決める)
/// </summary>
class PlayerStateBossGrabbed :public PlayerStateBase
{
public:
    PlayerStateBossGrabbed(std::weak_ptr<Player> pPlayer);
    ~PlayerStateBossGrabbed() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};
