#include "PlayerStateParry.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"

namespace
{
	//パリィの成立受付開始フレーム
	constexpr int kParryAcceptStartFrame = 0;

	//パリィの成立受付終了フレーム
	constexpr int kParryAcceptEndFrame = 20;

	//パリィの硬直フレーム
	constexpr int kParryStiffnessFrame = 13;
}

PlayerStateParry::PlayerStateParry(std::weak_ptr<Player> pPlayer):
	PlayerStateBase(pPlayer)
{
}

void PlayerStateParry::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//Parryへのアニメーションの状態遷移
	pPlayer->ChangeAnimation(Animation::AnimationState::Parry);

	pPlayer->SetIsDisplayPistol(false);

	pPlayer->StopMove();

	//少し寄る
	if (auto pCamera = pPlayer->GetCamera())
	{
		pCamera->StartParryZoom();
	}
}

void PlayerStateParry::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//フレームの更新
	parryAcceptFrame_++;

	//入力受付の条件
	bool isAccept = (parryAcceptFrame_ > kParryAcceptStartFrame) && ((parryAcceptFrame_ <= kParryAcceptEndFrame));

	//受付の開始と終了のときだけプレイヤーに伝える
	if (isAccept != isParryAccept_)
	{
		pPlayer->SetParryAccept(isAccept);
	}
	isParryAccept_ = isAccept;

	//硬直のフレームが終了しているかつアニメーションが終了していたら
	//Idle状態に遷移
	if (!isParryAccept_ && parryAcceptFrame_ > kParryStiffnessFrame)
	{
		if (pPlayer->IsAnimationEnd())
		{
			ReturnState();
			return;
		}
	}
}

void PlayerStateParry::Exit()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	isParryAccept_ = false;
	pPlayer->SetParryAccept(false);

	pPlayer->SetIsDisplayPistol(true);

	//途中で抜けたときも寄りを戻す
	if (auto pCamera = pPlayer->GetCamera())
	{
		pCamera->ClearTimedZoom();
	}
}
