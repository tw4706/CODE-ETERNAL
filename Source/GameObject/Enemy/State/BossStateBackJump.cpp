#include "BossStateBackJump.h"
#include "Enemy/EnemyBase.h"
#include "Enemy/Oppressor.h"
#include "Component/MoveComponent.h"
#include "GameTime.h"
#include "EffectManager.h"
#include "SoundManager.h"

namespace
{
	//跳ぶ距離
	constexpr float kJumpDistance = 400.0f;

	//滞空時間
	constexpr float kJumpTime = 0.6f;

	//跳んでいる間の重力
	constexpr float kJumpGravity = 3000.0f;

	//着地とみなすまでの最低時間
	constexpr float kMinFlyTime = 0.1f;

	//着地しなくても着地に移る時間
	constexpr float kMaxFlyTime = kJumpTime + 0.5f;
}

BossStateBackJump::BossStateBackJump(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void BossStateBackJump::Enter()
{
	//ボスの関数を呼ぶのでOppressorに変換
	auto pEnemy = std::dynamic_pointer_cast<Oppressor>(pEnemy_.lock());
	if (!pEnemy) return;

	pEnemy->StopMove();
	timer_ = 0.0f;

	//着地点を決める
	Vector3 landPos;
	MoveComponent* pMove = pEnemy->GetMoveComponent();
	if (!pMove || !pEnemy->FindBackJumpLandPos(kJumpDistance, landPos))
	{
		//跳べないときは跳ばずに終わる
		phase_ = Phase::End;
		pEnemy->OnEndBackJump();
		return;
	}

	const Vector3 startPos = pEnemy->GetPos();

	//横は滞空時間で着地点に着く速さ
	Vector3 velocity = (landPos - startPos) / kJumpTime;

	//縦は滞空時間で着地点の高さになる初速
	velocity.y = (landPos.y - startPos.y + 0.5f * kJumpGravity * kJumpTime * kJumpTime) / kJumpTime;

	pMove->SetGrounded(false);
	pMove->SetVelocity(velocity);

	pEnemy->ChangeAnimation(Animation::AnimationState::BossFall);
	phase_ = Phase::Jump;
}

void BossStateBackJump::Update()
{
	//ボスの関数を呼ぶのでOppressorに変換
	auto pEnemy = std::dynamic_pointer_cast<Oppressor>(pEnemy_.lock());
	if (!pEnemy) return;

	const float deltaTime = GameTime::GetDeltaTime();
	timer_ += deltaTime;

	switch (phase_)
	{
	case Phase::Jump:
	{
		MoveComponent* pMove = pEnemy->GetMoveComponent();
		if (!pMove) return;

		//MoveComponentの重力に足りない分を足す
		Vector3 velocity = pMove->GetVelocity();
		velocity.y -= (kJumpGravity - MoveComponent::kGravity) * deltaTime;
		pMove->SetVelocity(velocity);

		//跳びながらプレイヤーを向く
		pEnemy->RotateToPlayer(false);

		const bool isLanded = pMove->IsGrounded() && timer_ >= kMinFlyTime;
		if (isLanded || timer_ >= kMaxFlyTime)
		{
			pEnemy->StopMove();
			pEnemy->ChangeAnimation(Animation::AnimationState::BossJumpLand);
			EffectManager::GetInstance().Play(EffectManager::EffectType::BossLandDust, pEnemy->GetPos());
			SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::BossLand, pEnemy->GetPos());
			phase_ = Phase::Land;
			timer_ = 0.0f;
		}
		break;
	}

	case Phase::Land:
		//着地のアニメーションが終わったらボスに通知
		if (pEnemy->IsAnimationEnd())
		{
			phase_ = Phase::End;
			pEnemy->OnEndBackJump();
		}
		break;

	case Phase::End:
		break;
	}
}

void BossStateBackJump::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->StopMove();
}
