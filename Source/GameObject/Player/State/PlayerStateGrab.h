#pragma once
#include "PlayerStateBase.h"
class PlayerStateGrab :public PlayerStateBase
{
public:
    PlayerStateGrab(std::weak_ptr<Player> pPlayer);
    ~PlayerStateGrab() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:

    //時間
    float time_ = 0.0f;

    //ボタンの押したカウント数
    int pressButtonCount_ = 0;

    //ナイフで反撃中かどうか
    bool isEscaping_ = false;

    //ナイフが刺さったかどうか
    bool isCounterHit_ = false;
};

