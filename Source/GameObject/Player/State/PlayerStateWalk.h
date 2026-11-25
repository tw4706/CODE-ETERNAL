#pragma once
#include "PlayerStateBase.h"
class PlayerStateWalk :public PlayerStateBase
{
public:
    PlayerStateWalk(std::weak_ptr<Player> pPlayer);
    ~PlayerStateWalk() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    /// <summary>
    /// 入力方向に応じた歩きアニメーションへの切り替え
    /// </summary>
    void ChangeWalkAnimation(Player& player);
};

