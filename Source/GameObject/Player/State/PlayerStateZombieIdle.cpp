#include "PlayerStateZombieIdle.h"
#include "PlayerStateZombieWalk.h"
#include "PlayerStateZombieAttack.h"
#include "Player/Player.h"
#include "Input.h"

PlayerStateZombieIdle::PlayerStateZombieIdle(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateZombieIdle::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	pPlayer->ChangeAnimation(Animation::AnimationState::Idle);

	//速度をリセットして完全に停止
	pPlayer->StopMove();
}

void PlayerStateZombieIdle::Update()
{
    auto pPlayer = pPlayer_.lock();
    if (!pPlayer) return;

    if (Input::GetInstance().HasMoveInput())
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

void PlayerStateZombieIdle::Exit()
{
}
