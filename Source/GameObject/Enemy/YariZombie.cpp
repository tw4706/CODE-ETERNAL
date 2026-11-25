#include "YariZombie.h"
#include "State/EnemyStateThrust.h"
#include "Collider/CapsuleCollider.h"
#include "Player/Player.h"

namespace
{
	//モデルのパス
	const wchar_t* const kModelPath = L"Data/MV1/YariZombie.mv1";
}

YariZombie::YariZombie()
{
}

YariZombie::~YariZombie()
{
}

void YariZombie::Init()
{
	//モデルの読み込み
	model_.Load(kModelPath);

	//モデルの拡大率
	SetScale(Vector3(param_.modelScale, param_.modelScale, param_.modelScale));

	//アニメーションの初期化
	animation_.Init(model_.GetHandle());

	//状態とアニメーション名の紐づけ
	animation_.RegisterAnimName(Animation::AnimationState::Idle, L"YariZombie|Idle");
	animation_.RegisterAnimName(Animation::AnimationState::Walk, L"YariZombie|Yari_Chase");
	animation_.RegisterAnimName(Animation::AnimationState::Run, L"YariZombie|Yari_Chase");
	animation_.RegisterAnimName(Animation::AnimationState::Death, L"YariZombie|Death");
	animation_.RegisterAnimName(Animation::AnimationState::Damage, L"YariZombie|Damage");
	animation_.RegisterAnimName(Animation::AnimationState::Charge, L"YariZombie|Yari_Charge");
	animation_.RegisterAnimName(Animation::AnimationState::Thrust, L"YariZombie|Yari_Attack");
	animation_.RegisterAnimName(Animation::AnimationState::React, L"YariZombie|Yari_HitReact");
	animation_.RegisterAnimName(Animation::AnimationState::Stiffness, L"YariZombie|Stifness");
	animation_.RegisterAnimName(Animation::AnimationState::Recover, L"YariZombie|Yari_Recover");
	animation_.RegisterAnimName(Animation::AnimationState::Stagger, L"YariZombie|Yari_Headshot");
	animation_.RegisterAnimName(Animation::AnimationState::EnemyAttack, L"YariZombie|Yari_Attack");
	animation_.RegisterAnimName(Animation::AnimationState::Scream, L"YariZombie|Scream");
	animation_.RegisterAnimName(Animation::AnimationState::CautionIdle, L"YariZombie|CautionIdle");
	animation_.RegisterAnimName(Animation::AnimationState::Parried, L"YariZombie|Yari_HitReact");
	animation_.RegisterAnimName(Animation::AnimationState::ShakeOff, L"YariZombie|Yari_HitReact");
	animation_.RegisterAnimName(Animation::AnimationState::Knockback, L"YariZombie|KnockBack");
	animation_.RegisterAnimName(Animation::AnimationState::KnockbackGetUp, L"YariZombie|KnockBackGetUp");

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

void YariZombie::OnParried()
{
	//攻撃判定を消して怯ませる
	EndAttack();
	Stagger();

	//蹴りの相手にする
	if (auto pPlayer = blackboard_.targetPlayer.lock())
	{
		pPlayer->SetKickTarget(std::static_pointer_cast<EnemyBase>(shared_from_this()));
	}
}

void YariZombie::ChangeToAttackState()
{
	ChangeStateTo<EnemyStateThrust>();
}

const wchar_t* YariZombie::GetModelPath()
{
	return kModelPath;
}
