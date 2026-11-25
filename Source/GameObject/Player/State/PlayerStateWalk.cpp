#include "PlayerStateWalk.h"
#include "PlayerStateIdle.h"
#include "PlayerStateAim.h"
#include "PlayerStateRun.h"
#include "PlayerStateReload.h"
#include "PlayerStateKnifeAttack.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"
#include "Input.h"

PlayerStateWalk::PlayerStateWalk(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateWalk::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	ChangeWalkAnimation(*pPlayer);
}

void PlayerStateWalk::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

    //入力方向の更新
    MoveInput();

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
        pPlayer->ChangeState(std::make_shared<PlayerStateRun>(pPlayer_));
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

    //入力方向に応じてアニメーションを切り替える
    ChangeWalkAnimation(*pPlayer);
}

void PlayerStateWalk::Exit()
{
}

void PlayerStateWalk::ChangeWalkAnimation(Player& player)
{
	//入力方向に応じて前後左右の歩きアニメーションを混ぜ合わせる
	player.ChangeAnimation(Animation::AnimationState::Walk);
	player.SetAnimationBlendDirection(Input::GetInstance().GetRawMoveInput());
}
