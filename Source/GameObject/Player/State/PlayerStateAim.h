#pragma once
#include "PlayerStateBase.h"
class PlayerStateAim :public PlayerStateBase
{
public:
    PlayerStateAim(std::weak_ptr<Player> pPlayer);
    ~PlayerStateAim() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    /// <summary>
    /// 移動入力に応じた構えアニメーションへの切り替え
    /// </summary>
    void ChangeAimAnimation(Player& player);
};

