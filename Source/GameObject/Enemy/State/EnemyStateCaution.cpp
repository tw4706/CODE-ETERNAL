#include "EnemyStateCaution.h"
#include "Enemy/EnemyBase.h"
#include "Angle.h"
#include "GameTime.h"
#include "SoundManager.h"
#include <DxLib.h>
#include <cmath>

namespace
{
	//目標にこれより近づいたら到着したとみなす距離
	constexpr float kArriveDistance = 10.0f;

	//見回すときに左右へ振る角度
	constexpr float kLookAngle = DegToRad(60.0f);

	//見回しで左右に1往復する時間
	constexpr float kLookPeriod = 4.0f;

	//着いてから見回し続ける時間。1.5往復で正面に戻ったところで終わる
	constexpr float kLookDuration = kLookPeriod * 1.5f;

	//見失った位置を調べるのをあきらめるまでの時間
	constexpr float kSearchMaxTime = 15.0f;

	//経路を作り直す間隔
	constexpr float kRePathInterval = 1.0f;
}

EnemyStateCaution::EnemyStateCaution(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateCaution::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	createPathTime_ = 0.0f;

	//警戒に入ったら足を止めて様子をうかがう
	pEnemy->StopMove();
	pEnemy->ChangeAnimation(Animation::AnimationState::CautionIdle);

	pEnemy->RequestPath(pEnemy->GetBlackboard().lastKnownPlayerPos);
}

void EnemyStateCaution::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	createPathTime_ += GameTime::GetDeltaTime();

	//一定時間ごとに、最後に見た位置への経路を作り直す
	if (createPathTime_ >= kRePathInterval)
	{
		createPathTime_ = 0.0f;
		pEnemy->RequestPath(pEnemy->GetBlackboard().lastKnownPlayerPos);
	}

	//移動コンポーネントの取得
	MoveComponent* pMove = pEnemy->GetMoveComponent();
	if (!pMove) return;

	//プレイヤーが見えているかの取得
	bool isSeePlayer = pEnemy->GetBlackboard().canSeePlayer;

	//最後にプレイヤーを見た位置への水平方向のベクトル
	Vector3 toGoal = pEnemy->GetBlackboard().lastKnownPlayerPos - pEnemy->GetPos();
	toGoal.y = 0.0f;

	//経路上で次に向かう点への水平方向のベクトル
	Vector3 target = pEnemy->IsPathFinished() ? pEnemy->GetBlackboard().lastKnownPlayerPos : pEnemy->GetPathTarget();
	Vector3 dir = target - pEnemy->GetPos();
	dir.y = 0.0f;

	//発見ゲージが満タンになったら、その場でプレイヤーの方を向いて叫ぶ
	if (pEnemy->GetBlackboard().isScreaming)
	{
		pEnemy->StopMove();
		pEnemy->UpdateRotate(Character::DirToYaw(toGoal));
		if (pEnemy->GetAnimationState() != Animation::AnimationState::Scream)
		{
			pEnemy->ChangeAnimation(Animation::AnimationState::Scream);
			StopScreamSe();
			screamSeHandle_ = SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::ZombieScream, pEnemy->GetHeadPos());
		}

		//叫び終わるまで待つ
		if (pEnemy->GetAnimationState() == Animation::AnimationState::Scream && !pEnemy->IsAnimationEnd()) return;
		pEnemy->SetScreaming(false);

		//叫びのアニメーションに合わせて声を切る
		StopScreamSe();
	}

	if (isSeePlayer)
	{
		//プレイヤーが見えている場合は足を止める
		pEnemy->StopMove();
		pEnemy->ChangeAnimation(Animation::AnimationState::CautionIdle);

		//プレイヤーの方向を向く
		pEnemy->UpdateRotate(Character::DirToYaw(toGoal));

		//見えている間は見回さず、次に見失ったら調べ直す
		isLooking_ = false;
		isSearchDone_ = false;
		searchTime_ = 0.0f;
		pEnemy->SetSearching(false);
	}
	else
	{
		//見失ったら、最後に見た位置へ行って見回し終わるまではゲージが0になっても警戒を続ける
		if (!isSearchDone_)
		{
			pEnemy->SetSearching(true);
			searchTime_ += GameTime::GetDeltaTime();

			//たどり着けない場合に備えて、時間がたったら調べるのをやめる
			if (searchTime_ >= kSearchMaxTime) FinishSearch(*pEnemy);
		}

		//目標位置に着いたら止まって見回す
		if (toGoal.Length() < kArriveDistance)
		{
			pEnemy->StopMove();
			pEnemy->ChangeAnimation(Animation::AnimationState::CautionIdle);

			//着いたときの向きを中心に左右へゆっくり往復する
			if (!isLooking_)
			{
				isLooking_ = true;
				lookTime_ = 0.0f;
				lookBaseYaw_ = Character::DirToYaw(pEnemy->GetForwardVec());
			}
			lookTime_ += GameTime::GetDeltaTime();
			float swing = std::sin(lookTime_ * DX_TWO_PI_F / kLookPeriod) * kLookAngle;
			pEnemy->UpdateRotate(lookBaseYaw_ + swing);

			//決めた時間見回したら調べ終わり
			if (lookTime_ >= kLookDuration) FinishSearch(*pEnemy);
			return;
		}

		//歩き出したら次に着いたときに見回しをやり直す
		isLooking_ = false;

		pEnemy->ChangeAnimation(Animation::AnimationState::Walk);

		//目標の方向へ移動速度で進む
		dir = dir.Normalize();
		Vector3 velocity = pMove->GetVelocity();
		velocity.x = dir.x * pEnemy->GetMoveSpeed();
		velocity.z = dir.z * pEnemy->GetMoveSpeed();
		pMove->SetVelocity(velocity);

		//進む方向を向く
		pEnemy->UpdateRotate(Character::DirToYaw(dir));
	}
}

void EnemyStateCaution::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//別の状態に移ったときに滑り続けないよう止めておく
	pEnemy->StopMove();

	//叫びの途中で別の状態に移った場合も解除しておく
	pEnemy->SetScreaming(false);
	StopScreamSe();

	//調べている途中で別の状態に移った場合も解除しておく
	pEnemy->SetSearching(false);
}

void EnemyStateCaution::FinishSearch(EnemyBase& enemy)
{
	//調べ終わったので、ゲージが0なら警戒をやめられるようにする
	isSearchDone_ = true;
	enemy.SetSearching(false);
}

void EnemyStateCaution::StopScreamSe()
{
	SoundManager::GetInstance().StopSeHandle(screamSeHandle_);
	screamSeHandle_ = -1;
}
