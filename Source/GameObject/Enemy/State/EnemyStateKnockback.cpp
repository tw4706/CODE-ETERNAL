#include "EnemyStateKnockback.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"
#include <algorithm>

namespace
{
	//アニメーションが見つからなかったときでも抜けられるようにする最大時間
	constexpr float kKnockbackMaxTime = 7.0f;

	//倒れてから起き上がり始めるまでの時間(吹っ飛びアニメの開始から)
	constexpr float kGetUpStartTime = 1.5f;

	//アニメーションで体が宙を飛んで着地するまでの時間
	constexpr float kFlyTime = 0.8f;

	//アニメーションの見た目に合う最低の吹っ飛び距離
	constexpr float kMinFlyDistance = 135.0f;
}

EnemyStateKnockback::EnemyStateKnockback(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateKnockback::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Knockback);
	time_ = 0.0f;
	isGettingUp_ = false;

	//減速しながら滑る距離は初速×時間÷2なので、着地までに必要な距離を飛ぶ初速を求める
	float distance = pEnemy->GetKnockbackSpeed() * pEnemy->GetKnockbackTime() * 0.5f;
	distance = (std::max)(distance, kMinFlyDistance);
	flySpeed_ = distance * 2.0f / kFlyTime;
}

void EnemyStateKnockback::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	time_ += GameTime::GetDeltaTime();

	//時間とともに減速しながら後ろへ滑る
	float rate = 1.0f - (std::min)(time_ / kFlyTime, 1.0f);
	Vector3 velocity = pEnemy->GetMoveComponent()->GetVelocity();
	Vector3 slide = pEnemy->GetKnockbackDir() * (flySpeed_ * rate);
	velocity.x = slide.x;
	velocity.z = slide.z;
	pEnemy->GetMoveComponent()->SetVelocity(velocity);

	//倒れて落ち着いたら起き上がりのアニメーションへ
	if (!isGettingUp_ && (time_ >= kGetUpStartTime || pEnemy->IsAnimationEnd()))
	{
		pEnemy->ChangeAnimation(Animation::AnimationState::KnockbackGetUp);
		isGettingUp_ = true;
		return;
	}

	//起き上がりきったらノックバック終了を通知
	if ((isGettingUp_ && pEnemy->IsAnimationEnd()) || time_ >= kKnockbackMaxTime)
	{
		pEnemy->OnKnockbackEnd();
	}
}

void EnemyStateKnockback::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//途中で抜けたときも止めてノックバックを終わらせる
	pEnemy->StopMove();
	pEnemy->OnKnockbackEnd();
}
