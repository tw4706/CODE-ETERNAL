#include "PlayerStateZombieAttack.h"
#include "PlayerStateZombieIdle.h"
#include "PlayerStateZombieWalk.h"
#include "Player/Player.h"
#include "Input.h"

PlayerStateZombieAttack::PlayerStateZombieAttack(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateZombieAttack::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	pPlayer->ChangeAnimation(Animation::AnimationState::EnemyAttack);

	//速度をリセットして完全に停止
	pPlayer->StopMove();

	//攻撃の開始
	pPlayer->StartAttack();
}

void PlayerStateZombieAttack::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	if (pPlayer->IsAnimationEnd())
	{
		//変装の解除
		pPlayer->CancelDisguise();

		//変装中のステートに戻る
		if (Input::GetInstance().HasMoveInput())
		{
			pPlayer->ChangeState(std::make_shared<PlayerStateZombieWalk>(pPlayer_));
			return;
		}

		pPlayer->ChangeState(std::make_shared<PlayerStateZombieIdle>(pPlayer_));
		return;
	}
}

void PlayerStateZombieAttack::Exit()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//攻撃を終わらせる
	pPlayer->EndAttack();
}
