#include "PlayerStateIdle.h"
#include "PlayerStateWalk.h"
#include "PlayerStateAim.h"
#include "PlayerStateReload.h"
#include "PlayerStateKnifeAttack.h"
#include "Player/Player.h"
#include "Input.h"

PlayerStateIdle::PlayerStateIdle(std::weak_ptr<Player> pPlayer):
	PlayerStateBase(pPlayer)
{
}

void PlayerStateIdle::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

    pPlayer->ChangeAnimation(Animation::AnimationState::Idle);

    //速度をリセットして完全に停止
    pPlayer->StopMove();
}

void PlayerStateIdle::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

    if (Input::GetInstance().HasMoveInput())
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateWalk>(pPlayer_));
        return;
    }

    if (Input::GetInstance().IsPressed("aim"))
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateAim>(pPlayer_));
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

void PlayerStateIdle::Exit()
{
}
