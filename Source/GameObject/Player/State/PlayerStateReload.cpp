#include "PlayerStateReload.h"
#include "Player/Player.h"
#include "GameTime.h"
#include "Input.h"
#include "SoundManager.h"
#include "Weapon/Pistol.h"

PlayerStateReload::PlayerStateReload(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateReload::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	SoundManager::GetInstance().PlaySe(SoundManager::SeType::Reload);
	pPlayer->EmitNoise(pPlayer->GetParam().reloadNoise, NoiseBoard::NoiseType::Action);

	isWalkReload_ = Input::GetInstance().HasMoveInput();
	isEndSePlayed_ = false;

	if (isWalkReload_)
	{
		//入力方向に応じて前後左右の歩きアニメーションを混ぜ合わせる
		pPlayer->ChangeAnimation(Animation::AnimationState::WalkReload);
		pPlayer->SetAnimationBlendDirection(Input::GetInstance().GetRawMoveInput());
	}
	else
	{
		//アニメーションの変更
		pPlayer->ChangeAnimation(Animation::AnimationState::Reload);
	}
}

void PlayerStateReload::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//入力方向の更新
	MoveInput();

	//マガジンが入るところで終わりの音を鳴らす
	const bool isAnimationEnd = pPlayer->IsAnimationEnd();
	if (!isEndSePlayed_ && (isAnimationEnd || pPlayer->GetAnimationProgress() >= pPlayer->GetParam().reloadEndSeRate))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::ReloadEnd);
		isEndSePlayed_ = true;
	}

	//リロードアニメーションが終了したら
	if (isAnimationEnd)
	{
		pPlayer->Reload();
		ReturnState();
		return;
	}

	const auto& input = Input::GetInstance();
	const bool isMoving = input.HasMoveInput();

	//歩き出すか止まったら進み具合を引き継いで切り替える
	if (isMoving != isWalkReload_)
	{
		const float progress = pPlayer->GetAnimationProgress();
		pPlayer->ChangeAnimation(isMoving ? Animation::AnimationState::WalkReload : Animation::AnimationState::Reload);
		pPlayer->SetAnimationProgress(progress);
		isWalkReload_ = isMoving;
	}

	//歩いている間は方向を更新する
	if (isMoving)
	{
		pPlayer->SetAnimationBlendDirection(input.GetRawMoveInput());
	}
}

void PlayerStateReload::Exit()
{
}
