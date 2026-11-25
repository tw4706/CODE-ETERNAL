#include "PlayerStateBossGrabbed.h"
#include "PlayerStateIdle.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"
#include "Enemy/Oppressor.h"
#include "GameTime.h"
#include "SoundManager.h"

namespace
{
	//掴まれた瞬間のヒットストップの時間
	constexpr float kGrabHitStopTime = 0.08f;

	//カメラを押し込み切るまでの時間(持ち上げが終わるくらい)
	constexpr float kGrabCameraTime = 1.2f;
}

PlayerStateBossGrabbed::PlayerStateBossGrabbed(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateBossGrabbed::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	pPlayer->ChangeAnimation(Animation::AnimationState::BossGrabbed);
	pPlayer->SetIsDisplayPistol(false);

	//持ち上げている間は重力で落ちないようにする
	pPlayer->StopMove();
	if (auto pMove = pPlayer->GetMoveComponent()) pMove->SetUseGravity(false);

	auto pBoss = std::dynamic_pointer_cast<Oppressor>(pPlayer->GetGrabber());
	if (!pBoss) return;

	//ボスの方を向く
	pPlayer->FaceTarget(pBoss->GetPos());

	//下からボスを見上げるカメラ
	if (auto pCamera = pPlayer->GetCamera())
	{
		pCamera->StartBossGrabEvent(pBoss->GetNeckPos(), kGrabCameraTime);
	}

	GameTime::StartHitStop(kGrabHitStopTime);
	pPlayer->PlayPlayerBlood();
}

void PlayerStateBossGrabbed::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//離されたら(ボスがダウンしたなど)元に戻る
	auto pBoss = std::dynamic_pointer_cast<Oppressor>(pPlayer->GetGrabber());
	if (!pBoss)
	{
		pPlayer->ChangeState(std::make_shared<PlayerStateIdle>(pPlayer_));
		return;
	}

	//ボスの手に合わせて持ち上げる
	pPlayer->FollowGrabHand(pBoss->GetGrabHandPos());
	pPlayer->FaceTarget(pBoss->GetPos());
}

void PlayerStateBossGrabbed::Exit()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//投げ飛ばされたときはずらし分を位置に移してから来るので、ここでは0に戻すだけ
	pPlayer->SetDrawOffset(Vector3(0.0f, 0.0f, 0.0f));
	pPlayer->ClearGrabber();
	pPlayer->SetIsDisplayPistol(true);
	if (auto pMove = pPlayer->GetMoveComponent()) pMove->SetUseGravity(true);

	if (auto pCamera = pPlayer->GetCamera())
	{
		pCamera->EndEvent();
	}
}
