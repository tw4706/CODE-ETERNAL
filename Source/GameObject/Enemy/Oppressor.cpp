#include "Oppressor.h"
#include "Collider/CapsuleCollider.h"
#include "BehaviorTree/BTTask.h"
#include "BehaviorTree/BTSelector.h"
#include "BehaviorTree/BTSequence.h"
#include "Enemy/State/EnemyStateIdle.h"
#include "Enemy/State/EnemyStateChase.h"
#include "Enemy/State/EnemyStateAttack.h"
#include "Enemy/State/BossStateClaw.h"
#include "Enemy/State/BossStateDown.h"
#include "Enemy/State/BossStateFinish.h"
#include "Enemy/State/BossStateGetUp.h"
#include "Enemy/State/BossStateBackJump.h"
#include "Enemy/State/BossStateStalk.h"
#include "Enemy/State/EnemyStateParried.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"
#include "Stage/ThrowObject.h"
#include "NavMesh.h"
#include "DebugGui.h"
#include "GameTime.h"
#include "SoundManager.h"
#include "imgui.h"
#include <algorithm>

namespace
{
	//モデルのパス
	const wchar_t* const kModelPath = L"Data/MV1/Oppressor.mv1";

	//最大スタンゲージ
	constexpr float kMaxStunGauge = 100.0f;

	//1回の被弾で溜まるスタン値
	constexpr float kStunGaugePerHit = 10.0f;

	//1回のパリィで溜まるスタン値
	constexpr float kStunGaugePerParry = 40.0f;

	//はじかれ状態を続ける時間
	constexpr float kParriedMaxTime = 1.0f;

	//撃破に必要なフィニッシュの回数
	constexpr int kFinishNum = 3;

	//ブロックされている間隔
	constexpr float kBlockMargin = 40.0f;

	//爪攻撃を始める距離
	constexpr float kClawStartRange = 1000.0f;

	//攻撃のクールダウン中に様子をうかがい始める距離(これより遠ければ追跡する)
	constexpr float kStalkStartDistance = 800.0f;

	//爪攻撃を始める一番近い距離
	constexpr float kClawMinRange = 350.0f;

	//爪攻撃の判定が出始めるフレーム
	constexpr float kClawHitStartFrame = 12.0f;

	//爪攻撃の判定が消えるフレーム
	constexpr float kClawHitEndFrame = 20.0f;

	//投げ飛ばしのダメージ
	constexpr int kThrowDamage = 30;

	//掴む手のフレーム名
	const wchar_t* const kGrabHandFrameName = L"mixamorig:LeftHand";

	//パリィ成功時のスローの倍率
	constexpr float kParrySlowScale = 0.3f;

	//パリィ成功時のスローの時間
	constexpr float kParrySlowTime = 0.4f;

	//後ろへ跳ぶ着地点を探す回数(1回ごとに距離を半分にする)
	constexpr int kBackJumpTryNum = 2;
}

Oppressor::Oppressor()
{
}

Oppressor::~Oppressor()
{
}

void Oppressor::Init()
{
	//モデルの読み込み
	model_.Load(kModelPath);

	//モデルの拡大率
	SetScale(Vector3(param_.modelScale, param_.modelScale, param_.modelScale));

	//アニメーションの初期化
	animation_.Init(model_.GetHandle());

	//状態とアニメーション名の紐づけ
	animation_.RegisterAnimName(Animation::AnimationState::Idle, L"Oppressor|Idle");
	animation_.RegisterAnimName(Animation::AnimationState::Walk, L"Oppressor|Walk");
	animation_.RegisterAnimName(Animation::AnimationState::EnemyAttack, L"Oppressor|Attack");
	animation_.RegisterAnimName(Animation::AnimationState::Run, L"Oppressor|Run");
	animation_.RegisterAnimName(Animation::AnimationState::ClawAttack, L"Oppressor|Claw");
	animation_.RegisterAnimName(Animation::AnimationState::Down, L"Oppressor|Down");
	animation_.RegisterAnimName(Animation::AnimationState::DownHit, L"Oppressor|DownHit");
	animation_.RegisterAnimName(Animation::AnimationState::GetUp, L"Oppressor|GetUp");
	animation_.RegisterAnimName(Animation::AnimationState::Death, L"Oppressor|Death");
	animation_.RegisterAnimName(Animation::AnimationState::Parried, L"Oppressor|Parried_R");
	animation_.RegisterAnimName(Animation::AnimationState::BossGrabLift, L"Oppressor|GrabLift");
	animation_.RegisterAnimName(Animation::AnimationState::BossGrabThrow, L"Oppressor|GrabThrow");
	animation_.RegisterAnimName(Animation::AnimationState::BossFall, L"Oppressor|Fall");
	animation_.RegisterAnimName(Animation::AnimationState::BossLand, L"Oppressor|Land");
	animation_.RegisterAnimName(Animation::AnimationState::BossJumpLand, L"Oppressor|JumpLand");
	animation_.RegisterAnimName(Animation::AnimationState::Knockback, L"Oppressor|KnockBack");
	animation_.RegisterAnimName(Animation::AnimationState::KnockbackGetUp, L"Oppressor|KnockBackGetUp");
	animation_.RegisterAnimName(Animation::AnimationState::StalkLeft, L"Oppressor|Peek_L");
	animation_.RegisterAnimName(Animation::AnimationState::StalkRight, L"Oppressor|Peek_R");

	//掴む手のフレーム
	grabHandFrame_ = model_.SearchFrame(kGrabHandFrameName);

	//初期化時はIdle状態
	animation_.ChangeState(Animation::AnimationState::Idle);

	//パラメータの初期化
	SetMaxHP(param_.maxHp);
	SetMoveSpeed(param_.moveSpeed);

	//コンポーネントの追加
	AddComponent(std::make_unique<MoveComponent>());
	pMoveComponent_ = GetComponent<MoveComponent>();

	//ボスは見えていなくても常にプレイヤーを追う
	isAlwaysChase_ = true;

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

void Oppressor::OnDamage(int damage)
{
	//フィニッシュ中・起き上がり中・後ろへ跳んでいる間は何もしない
	if (isFinish_ || isGetUp_ || isBackJump_)return;

	//ダウン中はスタン値を溜めない
	if (isDown_) return;

	//どこに当たっても同じ数値分スタン値を溜める
	AddStun(kStunGaugePerHit);
}

Oppressor::AttackType Oppressor::ChooseAttack() const
{
	//デバッグで頼まれた攻撃があればそれを使う
	if (isDebugActing_ && debugForceAttack_ != AttackType::None) return debugForceAttack_;

	//間に車があるときは車だけを狙う
	if (const ThrowObject* pBlock = FindBlockingObject())
	{
		return pBlock->GetDistance(GetPos()) < param_.attackRange
			? AttackType::Object : AttackType::None;
	}

	if (!blackboard_.canSeePlayer) return AttackType::None;

	const float distance = blackboard_.distanceToPlayer;
	if (blackboard_.distanceToPlayer < param_.attackRange) return AttackType::Punch;
	if (distance >= kClawMinRange && distance < kClawStartRange) return AttackType::Claw;

	return AttackType::None;
}

void Oppressor::ApplyAttackHitTime()
{
	const bool isClaw = (attackType_ == AttackType::Claw);
	attackHitStartTime_ = isClaw ? kClawHitStartFrame : param_.attackHitStartFrame;
	attackHitEndTime_ = isClaw ? kClawHitEndFrame : param_.attackHitEndFrame;
}

void Oppressor::AddStun(float amount)
{
	stunGauge_ += amount;

	//満タンになったらダウンさせる
	if (stunGauge_ >= kMaxStunGauge)
	{
		isDown_ = true;
		stunGauge_ = 0.0f;
		SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::EnemyHit, GetHeadPos());
	}
}

float Oppressor::GetParriedMaxTime() const
{
	return kParriedMaxTime;
}

void Oppressor::OnAttackHit(Character& target)
{
	//パリィされたかどうか
	const bool isParried = target.IsParrying();

	EnemyBase::OnAttackHit(target);

	if (!isParried) return;

	//はじかれる腕に合わせてアニメーションを選ぶ
	//殴りは右腕、爪は左腕
	animation_.RegisterAnimName(Animation::AnimationState::Parried,
		attackType_ == AttackType::Claw ? L"Oppressor|Parried_L" : L"Oppressor|Parried_R");

	if (auto pPlayer = blackboard_.targetPlayer.lock())
	{
		pPlayer->SetFinishTarget(std::static_pointer_cast<EnemyBase>(shared_from_this()));
	}

	//ヒットストップが明けたらスローにする
	GameTime::StartSlow(kParrySlowScale, kParrySlowTime);

	//スタン値を溜めて攻撃を止める
	AddStun(kStunGaugePerParry);
	EndAttack();

	//ダウンを優先する
	if (isDown_) OnParriedEnd();
}

void Oppressor::OnAttackHitObject(ThrowObject& object)
{
	//爪では物を飛ばさない
	if (attackType_ == AttackType::Claw) return;

	//1回の殴りで飛ばすのは1つだけ
	if (isObjectLaunched_) return;

	// 間の車があるときは、別の車を飛ばさないようにする
	if (pBlockObject_ && &object != pBlockObject_) return;

	auto pPlayer = blackboard_.targetPlayer.lock();
	if (!pPlayer) return;

	//殴った瞬間のプレイヤーの位置へ落とす
	isObjectLaunched_ = true;
	object.Launch(pPlayer->GetPos(), pPlayer, param_.attackDamage);
}

void Oppressor::OnAttackStart()
{
	isObjectLaunched_ = false;
	pBlockObject_ = FindBlockingObject();
	EnemyBase::OnAttackStart();
}

const ThrowObject* Oppressor::FindBlockingObject() const
{
	if (!pThrowObjects_) return nullptr;

	const ThrowObject* pNearest = nullptr;
	float nearestDistance = 0.0f;

	for (const auto& pObject : *pThrowObjects_)
	{
		if (!pObject->IsBlocking(GetPos(), blackboard_.lastKnownPlayerPos, kBlockMargin)) continue;

		const float distance = pObject->GetDistance(GetPos());
		if (!pNearest || distance < nearestDistance)
		{
			pNearest = pObject.get();
			nearestDistance = distance;
		}
	}
	return pNearest;
}

Vector3 Oppressor::GetGrabHandPos() const
{
	if (grabHandFrame_ == -1) return GetNeckPos();

	return MV1GetFramePosition(model_.GetHandle(), grabHandFrame_);
}

void Oppressor::ThrowPlayer()
{
	auto pPlayer = blackboard_.targetPlayer.lock();

	//自分が掴んでいるときだけ投げる
	if (!pPlayer || pPlayer->GetGrabber().get() != this) return;

	pPlayer->OnBossThrown(GetForwardVec(), kThrowDamage);
}

void Oppressor::OnBossDownEnd()
{
	isDown_ = false;
}

void Oppressor::OnStartFinished()
{
	isFinishApproach_ = false;
	isLastFinish_ = (finishCount_ + 1 >= kFinishNum);

	//最後のフィニッシュは当たった時点で倒す
	if (isLastFinish_)
	{
		finishCount_++;
		SetHP(0);
		return;
	}

	isFinish_ = true;

	//プレイヤーの位置を覚える
	if (auto pPlayer = blackboard_.targetPlayer.lock())
	{
		blackboard_.lastKnownPlayerPos = pPlayer->GetPos();
	}
}

void Oppressor::OnEndFinished()
{
	isFinish_ = false;
	finishCount_++;
	isGetUp_ = true;
}

void Oppressor::OnFinishApproach()
{
	isFinishApproach_ = true;
}

void Oppressor::OnCancelFinishApproach()
{
	isFinishApproach_ = false;
}

void Oppressor::OnFinishComboHit()
{
	//同じアニメーションへの切り替えは無視されるので、再生中なら頭からやり直す
	if (GetAnimationState() == Animation::AnimationState::DownHit)
	{
		SetAnimationProgress(0.0f);
	}
	else
	{
		ChangeAnimation(Animation::AnimationState::DownHit);
	}
}

void Oppressor::OnEndGetUp()
{
	isGetUp_ = false;

	//起き上がったら後ろへ跳ぶ
	isBackJump_ = true;
}

bool Oppressor::FindBackJumpLandPos(float distance, Vector3& landPos) const
{
	//プレイヤーと反対の向き
	Vector3 dir = GetPos() - blackboard_.lastKnownPlayerPos;
	dir.y = 0.0f;
	if (dir.LengthSq() < 0.0001f)
	{
		dir = GetForwardVec() * -1.0f;
		dir.y = 0.0f;
	}
	dir = dir.Normalize();

	for (int i = 0; i < kBackJumpTryNum; ++i)
	{
		const Vector3 pos = GetPos() + dir * distance;

		//歩ける場所で、間に壁がなければそこに決める
		const bool isWalkable = !navMesh_ || navMesh_->FindPolygonId(pos) != -1;
		if (isWalkable && HasLineOfSight(GetPos(), pos))
		{
			landPos = pos;
			return true;
		}
		distance *= 0.5f;
	}
	return false;
}

void Oppressor::OnEndBackJump()
{
	isBackJump_ = false;

	//着地したら攻撃のクールタイムを始める
	StartAttackCooldown();
}

void Oppressor::DrawDebugBossGui()
{
#ifdef _DEBUG
	ImGui::SeparatorText(U8("ボス"));

	//今どの段階にいるか
	const char* phase = U8("通常");
	if (IsDying()) phase = U8("死亡");
	else if (isFinish_) phase = U8("フィニッシュ中");
	else if (isGetUp_) phase = U8("起き上がり中");
	else if (isBackJump_) phase = U8("後ろへ跳び中");
	else if (isDown_) phase = U8("ダウン中");
	ImGui::Text(U8("状態: %s"), phase);

	//フィニッシュの回数の増減
	if (ImGui::InputInt(U8("フィニッシュ回数"), &finishCount_))
	{
		finishCount_ = std::clamp(finishCount_, 0, kFinishNum - 1);
	}
	ImGui::SameLine();
	ImGui::Text("/ %d", kFinishNum);

	//スタン値はダウン中も見えるようにそのまま動かせる
	ImGui::SliderFloat(U8("スタン値"), &stunGauge_, 0.0f, kMaxStunGauge);

	//通常時だけ押せるボタンと分ける
	const bool isBusy = IsDying() || isFinish_ || isGetUp_ || isBackJump_;

	ImGui::BeginDisabled(isBusy || isDown_);
	if (ImGui::Button(U8("ダウンさせる")))
	{
		isDown_ = true;
		stunGauge_ = 0.0f;

		//パリィを通さないので、とどめの相手をここで設定する
		if (auto pPlayer = blackboard_.targetPlayer.lock())
		{
			pPlayer->SetFinishTarget(std::static_pointer_cast<EnemyBase>(shared_from_this()));
		}
	}
	ImGui::EndDisabled();

	ImGui::SameLine();
	ImGui::BeginDisabled(isBusy || !isDown_);
	if (ImGui::Button(U8("ダウン解除")))
	{
		OnBossDownEnd();
	}
	ImGui::EndDisabled();

	ImGui::SameLine();
	ImGui::BeginDisabled(isBusy);
	if (ImGui::Button(U8("即死亡")))
	{
		SetHP(0);
		OnDeath();
	}
	ImGui::EndDisabled();

	//掴みのカメラを調整するために投げを止める
	ImGui::Checkbox(U8("掴んだまま止める(投げない)"), &isDebugHoldGrab_);
	if (isDebugHoldGrab_ && GetBlackboard().isPlayerGrabbed)
	{
		ImGui::SameLine();
		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), U8("掴み中 (外すと投げる)"));
	}

	//待機中に攻撃を選んでさせる
	if (isDebugIdle_)
	{
		ImGui::BeginDisabled(isBusy || isDown_ || isDebugActing_);
		if (ImGui::Button(U8("爪で掴んで投げる")))
		{
			debugForceAttack_ = AttackType::Claw;
			RequestDebugAction();
		}
		ImGui::SameLine();
		if (ImGui::Button(U8("殴る")))
		{
			debugForceAttack_ = AttackType::Punch;
			RequestDebugAction();
		}
		ImGui::EndDisabled();
	}
#endif
}

void Oppressor::BuildBehaviorTree()
{
	auto root = std::make_unique<BTSelector>();
	auto chase = std::make_unique<BTSequence>();
	auto attack = std::make_unique<BTSequence>();
	auto down = std::make_unique<BTSequence>();
	auto finish = std::make_unique<BTSequence>();
	auto getUp = std::make_unique<BTSequence>();
	auto backJump = std::make_unique<BTSequence>();
	auto stalk= std::make_unique<BTSequence>();

	//フィニッシュ中かどうかでtrueならフィニッシュ状態に
	finish->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			return isFinish_ ? BTStatus::Success : BTStatus::Failure;
		}));
	finish->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<BossStateFinish>();
			return BTStatus::Running;
		}));
	root->AddChild(std::move(finish));

	//起き上がり中かどうかでtrueなら起き上がり状態に
	getUp->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			return isGetUp_ ? BTStatus::Success : BTStatus::Failure;
		}));
	getUp->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<BossStateGetUp>();
			return BTStatus::Running;
		}));
	root->AddChild(std::move(getUp));

	//後ろへ跳んでいるかどうかでtrueなら後ろへ跳ぶ状態に
	backJump->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			return isBackJump_ ? BTStatus::Success : BTStatus::Failure;
		}));
	backJump->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<BossStateBackJump>();
			return BTStatus::Running;
		}));
	root->AddChild(std::move(backJump));

	//ダウン中かどうかでtrueならダウン状態に
	down->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			return isDown_ ? BTStatus::Success : BTStatus::Failure;
		}));
	down->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<BossStateDown>();
			return BTStatus::Running;
		}));
	root->AddChild(std::move(down));

	//パリィではじかれている間
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (!bb.isParried) return BTStatus::Failure;

			ChangeStateTo<EnemyStateParried>();
			return BTStatus::Running;
		}));

	//攻撃中かどうかでtrueなら攻撃状態に
	attack->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			//攻撃中は選び直さない
			if (bb.isAttacking) return BTStatus::Success;

			if (!bb.isAlert || bb.attackCooldown > 0.0f || bb.isPlayerGrabbed) return BTStatus::Failure;

			//距離と遮る物から攻撃を選ぶ
			attackType_ = ChooseAttack();
			ApplyAttackHitTime();
			return attackType_ != AttackType::None ? BTStatus::Success : BTStatus::Failure;
		}));
	attack->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (attackType_ == AttackType::Claw)
			{
				ChangeStateTo<BossStateClaw>();
			}
			else
			{
				ChangeStateTo<EnemyStateAttack>();
			}
			return BTStatus::Running;
		}));
	root->AddChild(std::move(attack));

	//攻撃のクールダウン中で、一定の距離まで来ていたら様子をうかがう状態に
	stalk->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			return bb.isAlert && bb.attackCooldown > 0.0f && bb.distanceToPlayer < kStalkStartDistance && !bb.isPlayerGrabbed
				? BTStatus::Success : BTStatus::Failure;
		}));
	stalk->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<BossStateStalk>();
			return BTStatus::Running;
		}));
	root->AddChild(std::move(stalk));

	//発見済みで見えているか,見失ってから時間がたっていないなら追跡状態に
	chase->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			return bb.isAlert && (bb.canSeePlayer || bb.lostSightPlayerTime < param_.stopChaseTime)
				? BTStatus::Success : BTStatus::Failure;
		}));
	chase->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<EnemyStateChase>();
			return BTStatus::Running;
		}));
	root->AddChild(std::move(chase));

	//当てはまらないならIdle状態に
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<EnemyStateIdle>();
			return BTStatus::Running;
		}));

	pRootNode_ = std::move(root);
}

const wchar_t* Oppressor::GetModelPath()
{
	return kModelPath;
}
