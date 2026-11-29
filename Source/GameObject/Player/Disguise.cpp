#include "Disguise.h"
#include "GameTime.h"
#include "Vector3.h"
#include <Dxlib.h>
#include <algorithm>
#include "EffectManager.h"
#include "SoundManager.h"

namespace
{
	//モデルのパス
	const wchar_t* const kModelPath = L"Data/MV1/Zombie.mv1";

	//モデルの拡大率
	const Vector3 kModelScale = { 0.9f,0.9f, 0.9f };
}

Disguise::Disguise()
{
}

Disguise::~Disguise()
{
}

void Disguise::Init()
{
	//モデルの読み込み
	disguiseModel_.Load(kModelPath);

	//アニメーションの初期化
	disguiseAnimation_.Init(disguiseModel_.GetHandle());

	//状態とアニメーション名の紐づけ
	disguiseAnimation_.RegisterAnimName(Animation::AnimationState::Idle, L"Zombie|Idle");
	disguiseAnimation_.RegisterAnimName(Animation::AnimationState::Walk, L"Zombie|Walk");
	disguiseAnimation_.RegisterAnimName(Animation::AnimationState::Run, L"Zombie|Run");
	disguiseAnimation_.RegisterAnimName(Animation::AnimationState::EnemyAttack, L"Zombie|Attack");

	//初期状態としてIdleを再生
	disguiseAnimation_.ChangeState(Animation::AnimationState::Idle);
}
void Disguise::Update(const Vector3& pos)
{
	//経過時間の取得
	float deltaTime = GameTime::GetDeltaTime();

	//アニメーションの更新
	disguiseAnimation_.Update(deltaTime);

	//時間を減らす
	disguiseTimer_ -= deltaTime;

	//0以下にならないようにする
	if (disguiseTimer_ < 0.0f)
	{
		disguiseTimer_ = 0.0f;
	}

	//変装していない間はクールタイムを減らす
	if (!IsDisguising())
	{
		cooldownTimer_ = (std::max)(cooldownTimer_ - deltaTime, 0.0f);
	}

	//前のフレームの通知を消す
	isStarted_ = false;
	isEnded_ = false;

	if (!isDisguised_ && IsDisguising())
	{
		//エフェクトの再生
		currentEffectHandle_ = EffectManager::GetInstance().Play(EffectManager::EffectType::ZombieTransform, pos);
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::Disguise);

		isDisguised_ = true;
		isStarted_ = true;
	}
	else if (isDisguised_ && !IsDisguising())
	{
		//変装解除エフェクトの再生
		currentEffectHandle_ = EffectManager::GetInstance().Play(EffectManager::EffectType::ZombieRelease, pos);
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::DisguiseRelease);

		isDisguised_ = false;
		isEnded_ = true;

		//解けた(時間切れ・見破られた・解除された)ところからクールタイムを始める
		cooldownTimer_ = cooldownTime_;
	}
}
void Disguise::Draw(const Matrix4x4& worldMat)
{
	//変装していないときは描画しない
	if (!isDisguised_) return;

	//拡縮を一番左に掛けて、プレイヤーと同じ位置・向きでゾンビの大きさにする
	Matrix4x4 scaleMat = Matrix4x4::Scale(kModelScale.x, kModelScale.y, kModelScale.z);
	disguiseModel_.SetMatrix(scaleMat * worldMat);
	disguiseModel_.Draw();
}

void Disguise::UseDisguise()
{
	//使用できない場合は何もしない
	if (!CanUseDisguise())return;

	disguiseTimer_ = disguiseTime_;
}

void Disguise::SetParam(float disguiseTime, float cooldownTime)
{
	disguiseTime_ = disguiseTime;
	cooldownTime_ = cooldownTime;
}

void Disguise::CancelDisguise()
{
	//残り時間を0にする
	disguiseTimer_ = 0.0f;
}

const wchar_t* Disguise::GetModelPath()
{
	return kModelPath;
}
