#include "TZombie.h"
#include "Collider/CapsuleCollider.h"

namespace
{
	//モデルのパス
	const wchar_t* const kModelPath = L"Data/MV1/Zombie.mv1";
}

TZombie::TZombie()
{
}

TZombie::~TZombie()
{
}

void TZombie::Init()
{
	//モデルの読み込み
	model_.Load(kModelPath);

	//モデルの拡大率
	SetScale(Vector3(param_.modelScale, param_.modelScale, param_.modelScale));

	//アニメーションの初期化
	animation_.Init(model_.GetHandle());

	//状態とアニメーション名の紐づけ
	animation_.RegisterAnimName(Animation::AnimationState::Idle, L"Zombie|Idle");
	animation_.RegisterAnimName(Animation::AnimationState::Walk, L"Zombie|Walk");
	animation_.RegisterAnimName(Animation::AnimationState::Run, L"Zombie|Run");
	animation_.RegisterAnimName(Animation::AnimationState::EnemyAttack, L"Zombie|Attack");
	animation_.RegisterAnimName(Animation::AnimationState::Damage, L"Zombie|Damage");
	animation_.RegisterAnimName(Animation::AnimationState::Death, L"Zombie|Dead");
	animation_.RegisterAnimName(Animation::AnimationState::React, L"Zombie|Fear");
	animation_.RegisterAnimName(Animation::AnimationState::Stagger, L"Zombie|Headshot");
	animation_.RegisterAnimName(Animation::AnimationState::ShakeOff, L"Zombie|ShakeOff");
	animation_.RegisterAnimName(Animation::AnimationState::Knockback, L"Zombie|KnockBack");
	animation_.RegisterAnimName(Animation::AnimationState::KnockbackGetUp, L"Zombie|KnockBackGetUp");
	animation_.RegisterAnimName(Animation::AnimationState::Scream, L"Zombie|Scream");
	animation_.RegisterAnimName(Animation::AnimationState::CautionIdle, L"Zombie|CautionIdle");
	animation_.RegisterAnimName(Animation::AnimationState::Parried, L"Zombie|Damage");

	//初期化時はIdle状態
	animation_.ChangeState(Animation::AnimationState::Idle);

	//パラメータの初期化
	SetMaxHP(param_.maxHp);
	SetMoveSpeed(param_.moveSpeed);

	//コンポーネントの追加
	AddComponent(std::make_unique<MoveComponent>());
	pMoveComponent_ = GetComponent<MoveComponent>();

	//当たり判定の設定
	SetSide(Side::Enemy);

	//押し出し専用のカプセル
	auto pMoveCollider = std::make_unique<CapsuleCollider>(param_.colliderRadius, param_.colliderHeight, Vector3(0.0f, param_.colliderCenterY, 0.0f));
	pMoveCollider->SetIsRaycastTarget(false);
	pMoveCollider->SetIsAttackTarget(false);
	AddComponent(std::move(pMoveCollider));

	//基底クラスの初期化
	EnemyBase::Init();
}

const wchar_t* TZombie::GetModelPath()
{
	return kModelPath;
}
