#include "PlayerStateThrown.h"
#include "PlayerStateIdle.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"
#include "ScreenEffect.h"
#include "GameTime.h"
#include "SoundManager.h"

namespace
{
	//着地とみなすまでの最低時間(飛んだ直後の接地を拾わないため)
	constexpr float kMinFlyTime = 0.2f;

	//着地しなくても倒れに移る時間
	constexpr float kMaxFlyTime = 2.0f;

	//倒れている時間
	constexpr float kDownTime = 1.0f;

	//赤い画面とブラーの時間
	constexpr float kThrowEffectTime = 1.0f;

	//投げられた瞬間の揺れ
	constexpr float kThrowShakeTime = 0.4f;
	constexpr float kThrowShakePower = 4.0f;

	//着地の揺れ
	constexpr float kLandShakeTime = 0.25f;
	constexpr float kLandShakePower = 3.0f;
}

PlayerStateThrown::PlayerStateThrown(std::weak_ptr<Player> pPlayer, const Vector3& dir, int damage) :
	PlayerStateBase(pPlayer),
	dir_(dir),
	damage_(damage)
{
}

void PlayerStateThrown::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//のけぞりに入らないよう、無敵にする前にダメージだけ受ける
	pPlayer->ApplyDamageOnly(damage_);
	pPlayer->SetDamaged(true);
	pPlayer->SetActionLock(true);
	pPlayer->SetIsDisplayPistol(false);

	pPlayer->ChangeAnimation(Animation::AnimationState::Thrown);

	//ボスの方を向いたまま背中から飛ぶ
	Vector3 dir = dir_;
	dir.y = 0.0f;
	if (dir.LengthSq() > 0.0001f) dir_ = dir.Normalize();
	pPlayer->FaceTarget(pPlayer->GetPos() - dir_);

	//飛んだ距離を測るために飛ぶ前の位置を覚える
	startPos_ = pPlayer->GetPos();

	if (auto pMove = pPlayer->GetMoveComponent())
	{
		pMove->SetUseGravity(true);
		pMove->SetGrounded(false);
		const PlayerParam& param = pPlayer->GetParam();
		pMove->SetVelocity(dir_ * param.throwSpeed + Vector3(0.0f, param.throwUpSpeed, 0.0f));
	}

	//赤い画面と放射状のブラー
	ScreenEffect::StartThrowEffect(kThrowEffectTime);

	if (auto pCamera = pPlayer->GetCamera())
	{
		pCamera->Shake(kThrowShakeTime, kThrowShakePower);
	}
}

void PlayerStateThrown::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	timer_ += GameTime::GetDeltaTime();

	switch (phase_)
	{
	case Phase::Fly:
	{
		auto pMove = pPlayer->GetMoveComponent();
		const bool isLanded = pMove && pMove->IsGrounded() && timer_ >= kMinFlyTime;
		if (isLanded || timer_ >= kMaxFlyTime)
		{
			//飛んだ距離を記録する
			Vector3 move = pPlayer->GetPos() - startPos_;
			move.y = 0.0f;
			pPlayer->SetLastThrownDistance(move.Length());

			pPlayer->StopMove();
			pPlayer->ChangeAnimation(Animation::AnimationState::ThrownDown);
			if (auto pCamera = pPlayer->GetCamera())
			{
				pCamera->Shake(kLandShakeTime, kLandShakePower);
			}
			EffectManager::GetInstance().Play(EffectManager::EffectType::LandDust, pPlayer->GetPos());
			SoundManager::GetInstance().PlaySe(SoundManager::SeType::PlayerFallGround);
			phase_ = Phase::Down;
			timer_ = 0.0f;
		}
		break;
	}

	case Phase::Down:
		//倒されたらそのまま
		if (pPlayer->IsDying()) return;

		if (timer_ >= kDownTime)
		{
			pPlayer->ChangeAnimation(Animation::AnimationState::ThrownGetUp);
			phase_ = Phase::GetUp;
			timer_ = 0.0f;
		}
		break;

	case Phase::GetUp:
		if (pPlayer->IsAnimationEnd())
		{
			pPlayer->ChangeState(std::make_shared<PlayerStateIdle>(pPlayer_));
		}
		break;
	}
}

void PlayerStateThrown::Exit()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	pPlayer->SetDamaged(false);
	pPlayer->SetActionLock(false);
	pPlayer->SetIsDisplayPistol(true);
}
