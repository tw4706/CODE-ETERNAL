#include "PlayerStateAim.h"
#include "PlayerStateWalk.h"
#include "PlayerStateIdle.h"
#include "PlayerStateShoot.h"
#include "PlayerStateReload.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"
#include "Input.h"
#include "SoundManager.h"

PlayerStateAim::PlayerStateAim(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateAim::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	ChangeAimAnimation(*pPlayer);
}

void PlayerStateAim::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	MoveInput();

	//向きをカメラに合わせる
	if (PlayerCamera* playerCamera = pPlayer->GetCamera())
	{
		Vector3 rotate = pPlayer->GetRotate();
		rotate.y = playerCamera->GetYaw();
		pPlayer->SetRotate(rotate);
	}

	//エイムしなくなったらIdle状態へ戻る
	if (!Input::GetInstance().IsPressed("aim"))
	{
		if (Input::GetInstance().HasMoveInput())
		{
			pPlayer->ChangeState(std::make_shared<PlayerStateWalk>(pPlayer_));
		}
		else
		{
			pPlayer->ChangeState(std::make_shared<PlayerStateIdle>(pPlayer_));
		}

		return;
	}

	//攻撃ボタンが押されたらShoot状態へ遷移
	if (Input::GetInstance().IsTriggered("attack"))
	{
		if(pPlayer->CanShoot())
		{
			pPlayer->ChangeState(std::make_shared<PlayerStateShoot>(pPlayer_));
		}
		else
		{
			SoundManager::GetInstance().PlaySe(SoundManager::SeType::EmptyShot);
			pPlayer->EmitNoise(pPlayer->GetParam().emptyShotNoise, NoiseBoard::NoiseType::Action);
		}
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

	//移動入力に応じてアニメーションを切り替える
	ChangeAimAnimation(*pPlayer);
}

void PlayerStateAim::Exit()
{
}

void PlayerStateAim::ChangeAimAnimation(Player& player)
{
	//止まっている時は構えたまま待機
	if (!Input::GetInstance().HasMoveInput())
	{
		player.ChangeAnimation(Animation::AnimationState::Aim);
		return;
	}

	//構えたまま歩く
	//入力方向に応じて前後左右のアニメーションを混ぜ合わせる
	player.ChangeAnimation(Animation::AnimationState::WalkAim);
	player.SetAnimationBlendDirection(Input::GetInstance().GetRawMoveInput());
}
