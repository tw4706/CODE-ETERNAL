#include "BossIntroEvent.h"
#include "Camera/PlayerCamera.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"
#include "EffectManager.h"
#include "SoundManager.h"

namespace
{
	//着地してからこちらを見るまでの時間
	constexpr float kLandTime = 0.5f;

	//落下する重力の強さ
	constexpr float kFallGravity = 3000.0f;
}

BossIntroEvent::BossIntroEvent()
{
}

BossIntroEvent::~BossIntroEvent()
{
}

void BossIntroEvent::Init(std::shared_ptr<EnemyBase> pBoss, PlayerCamera& camera, const BossIntroData& data, const Vector3& playerPos, const Vector3& landPos, bool useEventCamera)
{
	pBoss_ = pBoss;
	camera_ = &camera;
	useEventCamera_ = useEventCamera;
	data_ = data;
	landPos_ = landPos;
	playerPos_ = playerPos;
	startPos_ = pBoss_->GetPos();

	//滞空時間が書かれていないときの保険(0で割らないように)
	if (data_.jumpTime <= 0.0f) data_.jumpTime = 1.0f;

	//T秒後に着地点の高さになる上向きの初速
	jumpSpeedY_ = (landPos_.y - startPos_.y + 0.5f * kFallGravity * data_.jumpTime * data_.jumpTime) / data_.jumpTime;

	//着地点の先にカメラを置いて、屋上のボスを見上げる
	if (useEventCamera_) camera_->StartBossJumpEvent(startPos_, landPos_, 3.0f);

	//隠していたボスを出す
	pBoss_->SetHidden(false);

	//屋上では跳んでいく方(着地点)を向く
	FaceTo(landPos_ - startPos_);

	//まずは屋上で立たせて見せる
	pBoss_->ChangeAnimation(Animation::AnimationState::Idle);

	ChangePhase(Phase::Appear);
}

void BossIntroEvent::Update()
{
	phaseTime_ += GameTime::GetDeltaTime();

	//ボスのアニメーションを進める
	pBoss_->UpdateAnimationOnly();

	switch (phase_)
	{
	case Phase::Appear:

		//屋上で見せ終わったら跳ぶ
		if (phaseTime_ >= data_.appearTime) ChangePhase(Phase::Fall);
		break;

	case Phase::Fall:
	{
		//跳んでからの経過時間
		const float elapsedTime = phaseTime_;

		//対空時間
		const float jumpTime = data_.jumpTime;

		//始点から着地点へ、時間の割合だけ進める
		Vector3 bossPos = Vector3::Lerp(startPos_, landPos_, elapsedTime / jumpTime);

		//上に投げ上げた物の高さの式で上書き
		bossPos.y = startPos_.y + jumpSpeedY_ * elapsedTime - 0.5f * kFallGravity * elapsedTime * elapsedTime;

		//直地したらカメラを揺らす
		if (elapsedTime >= jumpTime)
		{
			bossPos = landPos_;

			//着地点のアップに切り替えて揺らす
			if (useEventCamera_) camera_->StartBossIntroEvent(landPos_, 3.0f);
			camera_->Shake(data_.landShakeTime, data_.landShakePower);

			//着地点に土煙を出す
			EffectManager::GetInstance().Play(EffectManager::EffectType::BossLandDust, landPos_);
			SoundManager::GetInstance().PlaySe(SoundManager::SeType::BossLand);

			//着地したらプレイヤーの方を向く
			FaceTo(playerPos_ - landPos_);

			ChangePhase(Phase::Land);
		}

		//位置の反映
		pBoss_->SetPos(bossPos);

		//カメラにボスを追わせる
		camera_->SetEventTarget(bossPos);
	}
	break;

	case Phase::Land:
		if (phaseTime_ >= kLandTime)
		{
			//プレイヤーを見て吠える
			SoundManager::GetInstance().PlaySe(SoundManager::SeType::BossScream);
			ChangePhase(Phase::Look);
		}
		break;

	case Phase::Look:

		//見せ終わったら戻る、戻らないならカメラを引き始め
		if (phaseTime_ >= data_.lookTime)
		{
			if (data_.leaveJumpTime > 0.0f)
			{
				ChangePhase(Phase::Leave);
			}
			else
			{
				camera_->EndEvent();
				ChangePhase(Phase::PullBack);
			}
		}
		break;

	case Phase::Leave:
	{
		const float elapsedTime = phaseTime_;
		const float leaveJumpTime = data_.leaveJumpTime;

		//着地点から元の場所へ跳んで戻る
		Vector3 bossPos = Vector3::Lerp(landPos_, startPos_, elapsedTime / leaveJumpTime);
		bossPos.y = landPos_.y + leaveJumpSpeedY_ * elapsedTime - 0.5f * kFallGravity * elapsedTime * elapsedTime;

		//戻ったら隠してカメラを引き始め
		if (elapsedTime >= leaveJumpTime)
		{
			bossPos = startPos_;
			pBoss_->SetHidden(true);
			camera_->EndEvent();
			ChangePhase(Phase::PullBack);
		}

		pBoss_->SetPos(bossPos);
		camera_->SetEventTarget(bossPos);
	}
	break;

	case Phase::PullBack:
		if (!camera_->IsReturning()) ChangePhase(Phase::End);

		break;

	case Phase::End:
		break;
	}
}

void BossIntroEvent::ChangePhase(Phase next)
{
	phase_ = next;
	phaseTime_ = 0.0f;

	//跳ぶときは落下のポーズ、着地で膝をつき、引きで起き上がる
	if (next == Phase::Fall) pBoss_->ChangeAnimation(Animation::AnimationState::BossFall);
	if (next == Phase::Land) pBoss_->ChangeAnimation(Animation::AnimationState::BossLand);

	//戻るときは元の場所を向いて跳ぶ
	if (next == Phase::Leave)
	{
		const float leaveJumpTime = data_.leaveJumpTime;
		leaveJumpSpeedY_ = (startPos_.y - landPos_.y + 0.5f * kFallGravity * leaveJumpTime * leaveJumpTime) / leaveJumpTime;
		FaceTo(startPos_ - landPos_);
		pBoss_->ChangeAnimation(Animation::AnimationState::BossFall);
	}

	if (next == Phase::PullBack) pBoss_->ChangeAnimation(Animation::AnimationState::GetUp);
}

void BossIntroEvent::FaceTo(const Vector3& dir)
{
	Vector3 flat = dir;
	flat.y = 0.0f;
	if (flat.LengthSq() < 0.0001f) return;

	Vector3 rotate = pBoss_->GetRotate();
	rotate.y = EnemyBase::DirToYaw(flat);
	pBoss_->SetRotate(rotate);
}
