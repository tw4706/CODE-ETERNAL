#include "PlayerStateZombieRun.h"
#include "PlayerStateZombieIdle.h"
#include "PlayerStateZombieWalk.h"
#include "PlayerStateZombieAttack.h"
#include "Player/Player.h"
#include "Input.h"

PlayerStateZombieRun::PlayerStateZombieRun(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateZombieRun::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	pPlayer->ChangeAnimation(Animation::AnimationState::Run);
}

void PlayerStateZombieRun::Update()
{
    auto pPlayer = pPlayer_.lock();
    if (!pPlayer) return;

    //“ü—Í•ûŒü‚ÌXV
    MoveInput(pPlayer->GetParam().zombieRunSpeedRate, true);

    //ó‘Ô‘JˆÚ
    if (!Input::GetInstance().HasMoveInput())
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateZombieIdle>(pPlayer_));
        return;
    }

    if (Input::GetInstance().IsTriggered("run"))
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateZombieWalk>(pPlayer_));
        return;
    }

    if (Input::GetInstance().IsTriggered("attack"))
    {
        pPlayer->ChangeState(std::make_shared<PlayerStateZombieAttack>(pPlayer_));
        return;
    }
}

void PlayerStateZombieRun::Exit()
{
}
