#include "PlayerStateRun.h"
#include "PlayerStateIdle.h"
#include "PlayerStateAim.h"
#include "PlayerStateReload.h"
#include "PlayerStateKnifeAttack.h"
#include "PlayerStateWalk.h"
#include "Player/Player.h"
#include "Input.h"


PlayerStateRun::PlayerStateRun(std::weak_ptr<Player> pPlayer):
	PlayerStateBase(pPlayer)
{
}

void PlayerStateRun::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

    pPlayer->ChangeAnimation(Animation::AnimationState::Run);
}

void PlayerStateRun::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

    //入力方向の更新
    MoveInput(pPlayer->GetParam().runSpeedRate, true);

    //状態遷移
    if (!Input::GetInstance().HasMoveInput())
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateIdle>(pPlayer_));
        return;
    }

    if (Input::GetInstance().IsPressed("aim"))
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateAim>(pPlayer_));
        return;
    }

    if (Input::GetInstance().IsTriggered("run"))
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateWalk>(pPlayer_));
        return;
    }

    if (Input::GetInstance().IsTriggered("attack"))
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateKnifeAttack>(pPlayer_));
        return;
    }

    //リロードできる場合はリロードする
    if (pPlayer->CanReload())
    {
        if (Input::GetInstance().IsTriggered("reload"))
        {
            pPlayer->ChangeState(std::make_shared<PlayerStateReload>(pPlayer_));
            return;
        }
    }

}

void PlayerStateRun::Exit()
{
}
