#include "BossStateStalk.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"
#include "Vector3.h"
#include "Component/MoveComponent.h"
#include <DxLib.h>
#include <algorithm>

namespace
{
	//様子をうかがうときに保ちたいプレイヤーとの距離
	constexpr float kKeepDistance = 500.0f;

	//距離の補正が最大になる、理想の距離とのずれ
	constexpr float kDistanceRange = 200.0f;

	//距離の補正の強さ(横移動に対してどれだけ寄る・離れるか)
	constexpr float kDistanceCorrectRate = 0.7f;

	//様子をうかがうときの移動の速さ(追跡より遅く)
	constexpr float kStalkSpeed = 100.0f;

	//速度を目標に近づける割合
	constexpr float kMoveLerpRate = 5.0f;

	//回る向きを変えるまでの時間
	constexpr float kFlipSideTime = 2.5f;

	//引っかかりを調べる間隔
	constexpr float kStuckCheckInterval = 0.5f;

	//この間隔でこれ以下しか進めていなければ引っかかったとみなす
	constexpr float kStuckDistance = kStalkSpeed * kStuckCheckInterval * 0.3f;

	//上方向
	const Vector3 kUp = Vector3{ 0.0f,1.0f,0.0f };
}

BossStateStalk::BossStateStalk(std::weak_ptr<EnemyBase> pEnemy):
	EnemyStateBase(pEnemy)
{
}

void BossStateStalk::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy)return;

	//最初に回る向きはランダムに決める
	side_ = (GetRand(1) == 0) ? 1.0f : -1.0f;
	sideTime_ = 0.0f;
	stuckCheckTime_ = 0.0f;
	stuckCheckPos_ = pEnemy->GetPos();

	pEnemy->ChangeAnimation(side_ > 0.0f ? Animation::AnimationState::StalkLeft : Animation::AnimationState::StalkRight);
}

void BossStateStalk::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy)return;

	float deltaTime = GameTime::GetDeltaTime();

	//一定時間ごとに回る向きを変える
	sideTime_ += deltaTime;
	if (sideTime_ >= kFlipSideTime)
	{
		FlipSide();
	}

	//壁や物に引っかかってほとんど進めていなければ逆回りにする
	stuckCheckTime_ += deltaTime;
	if (stuckCheckTime_ >= kStuckCheckInterval)
	{
		Vector3 moved = pEnemy->GetPos() - stuckCheckPos_;
		moved.y = 0.0f;
		if (moved.Length() < kStuckDistance)
		{
			FlipSide();
		}
		stuckCheckTime_ = 0.0f;
		stuckCheckPos_ = pEnemy->GetPos();
	}

	//敵からプレイヤーへの水平なベクトル
	Vector3 toPlayer = pEnemy->GetBlackboard().lastKnownPlayerPos - pEnemy->GetPos();
	toPlayer.y = 0.0f;
	float distance = toPlayer.Length();
	if (distance <= 0.0f) return;
	Vector3 dir = toPlayer / distance;

	//プレイヤーを中心に回る横方向(dir × 上 で左側になる)
	Vector3 sideDir = dir.Cross(kUp) * side_;

	//理想の距離より遠ければ寄り、近ければ離れる(-1～1)
	float correct = std::clamp((distance - kKeepDistance) / kDistanceRange, -1.0f, 1.0f);

	//横移動と距離の補正を合わせた移動方向
	Vector3 moveDir = (sideDir + dir * (correct * kDistanceCorrectRate)).Normalize();

	//落下の速度は残して、水平方向の速度だけ目標に近づける
	MoveComponent* pMove = pEnemy->GetMoveComponent();
	if (pMove)
	{
		Vector3 velocity = pMove->GetVelocity();
		Vector3 targetVel = moveDir * kStalkSpeed;
		float lerpRate = std::clamp(deltaTime * kMoveLerpRate, 0.0f, 1.0f);
		velocity.x = Vector3::Lerp(velocity.x, targetVel.x, lerpRate);
		velocity.z = Vector3::Lerp(velocity.z, targetVel.z, lerpRate);
		pMove->SetVelocity(velocity);
	}

	//横歩きなので、体は常にプレイヤーへ向ける
	pEnemy->RotateToPlayer(false);
}

void BossStateStalk::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//別の状態に移ったときに滑り続けないよう止めておく
	pEnemy->StopMove();
}

void BossStateStalk::FlipSide()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	side_ *= -1.0f;
	sideTime_ = 0.0f;
	stuckCheckTime_ = 0.0f;
	stuckCheckPos_ = pEnemy->GetPos();

	pEnemy->ChangeAnimation(side_ > 0.0f ? Animation::AnimationState::StalkLeft : Animation::AnimationState::StalkRight);
}
