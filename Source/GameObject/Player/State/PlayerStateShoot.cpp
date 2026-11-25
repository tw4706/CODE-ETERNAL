#include "PlayerStateShoot.h"
#include "Player/Player.h"
#include "Input.h"

PlayerStateShoot::PlayerStateShoot(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateShoot::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//弾を生成する
	pPlayer->Shoot();

	pPlayer->ChangeAnimation(Animation::AnimationState::Attack);
}

void PlayerStateShoot::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//入力方向の更新
	MoveInput();

	//アニメーションが終了したら
	if (pPlayer->IsAnimationEnd())
	{
		//入力に合わせて元のステートへ戻る
		ReturnState();
		return;
	}
}

void PlayerStateShoot::Exit()
{
}
