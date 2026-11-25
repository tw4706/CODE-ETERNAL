#include "PlayerStateZombieWalk.h"
#include "PlayerStateZombieIdle.h"
#include "PlayerStateZombieRun.h"
#include "PlayerStateZombieAttack.h"
#include "Player/Player.h"
#include "Input.h"

PlayerStateZombieWalk::PlayerStateZombieWalk(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateZombieWalk::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	pPlayer->ChangeAnimation(Animation::AnimationState::Walk);
}

void PlayerStateZombieWalk::Update()
{
    auto pPlayer = pPlayer_.lock();
    if (!pPlayer) return;

    //“ü—Í•ûŒü‚ÌXV
    MoveInput(pPlayer->GetParam().zombieWalkSpeedRate, true);

    //ó‘Ô‘JˆÚ
    if (!Input::GetInstance().HasMoveInput())
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateZombieIdle>(pPlayer_));
        return;
    }

    if (Input::GetInstance().IsTriggered("run"))
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateZombieRun>(pPlayer_));
        return;
    }

    if (Input::GetInstance().IsTriggered("attack"))
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateZombieAttack>(pPlayer_));
        return;
    }
}

void PlayerStateZombieWalk::Exit()
{
}
