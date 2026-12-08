#include "Player.h"
#include "Angle.h"
#include "GameTime.h"
#include "Input.h"
#include "Physics.h"
#include "Weapon/Pistol.h"
#include "Weapon/Knife.h"
#include "Player/State/PlayerStateBase.h"
#include "Player/State/PlayerStateIdle.h"
#include "Player/State/PlayerStateRun.h"
#include "Player/State/PlayerStateParry.h"
#include "Player/State/PlayerStateZombieIdle.h"
#include "Player/State/PlayerStateZombieRun.h"
#include "Player/State/PlayerStateZombieWalk.h"
#include "Player/State/PlayerStateWalk.h"
#include "Player/State/PlayerStateAim.h"
#include "Player/State/PlayerStateGrab.h"
#include "Player/State/PlayerStateBossGrabbed.h"
#include "Player/State/PlayerStateThrown.h"
#include "Player/State/PlayerStateKick.h"
#include "Player/State/PlayerStateFinish.h"
#include "Player/State/PlayerStateDamage.h"
#include "../Camera/PlayerCamera.h"
#include "Collider/CapsuleCollider.h"
#include "Enemy/EnemyBase.h"
#include "DebugRenderer.h"
#include "EffekseerForDXLib.h"
#include "EffectManager.h"
#include "SoundManager.h"
#include "NoiseBoard.h"
#include "Game.h"
#include<memory>
#include<algorithm>
#include<cmath>

namespace
{
	//片足がもう片足よりこれだけ高くなったら上がったとみなす
	constexpr float kStepRaiseHeight = 4.0f;

	//上がった足がここまで下りたら着いたとみなす
	constexpr float kStepLandHeight = 1.5f;

	/// <summary>
	/// レイキャストの結果が敵の頭に当たっているか
	/// </summary>
	/// <param name="hit">レイキャストの結果</param>
	/// <returns>敵の頭のコライダーに当たっていればtrue</returns>
	bool IsHeadShot(const Physics::HitResult& hit)
	{
		//敵でなければ頭はない
		auto* pEnemy = dynamic_cast<const EnemyBase*>(hit.pOther);
		if (!pEnemy) return false;

		return pEnemy->IsHeadCollider(hit.pCollider);
	}

	//プレイヤーモデルのパス
	const wchar_t* const kModelPath = L"Data/MV1/Player.mv1";

	//補間速度
	constexpr float kLerpRate = 0.08f;

	//カメラのターゲットY座標
	constexpr float kCameraTargetY = 150.0f;

	//構えて歩くときに、方向ごとにモデルをずらす角度
	constexpr float kAimYawOffsetLeft = DegToRad(1.0f);
	constexpr float kAimYawOffsetRight = DegToRad(-10.0f);
	constexpr float kAimYawOffsetBack = DegToRad(-20.0f);

	//モデルのずらす角度を目標に近づける割合
	constexpr float kAimYawLerpRate = 0.2f;

	//銃口と狙っている点が近すぎて向きが求まらないとみなす距離
	constexpr float kMinAimDistance = 1.0f;

	//構えているときに銃を狙っている点へ向けるために回してよい最大の角度
	constexpr float kMaxGunAimAngle = DegToRad(20.0f);

	//透明になる最低距離と最高距離
	constexpr float kMinOpacityDistance = 10.0f;
	constexpr float kMaxOpacityDistance = 80.0f;

	//透明度の最低値の割合
	constexpr float kMinOpacityRate = 0.1f;

	//ナイフが当たったときに血を出す高さ
	constexpr float kKnifeBloodDownOffset = 20.0f;

	//蹴りが当たったときに衝撃のエフェクトを出す高さ(首からどれだけ下げるか)
	constexpr float kKickHitDownOffset = 20.0f;

	//パリィのヒットストップの時間
	constexpr float kParryHitStopTime = 0.06f;

	//パリィ成功時の揺れの時間
	constexpr float kParryShakeTime = 0.15f;

	//パリィ成功時の揺れの強さ
	constexpr float kParryShakePower = 1.5f;

	//ボスに持ち上げられたとき、手から胸までの高さ
	constexpr float kGrabHandToChestY = 25.0f;

	//持ち上げられた位置へ寄せる補間割合
	constexpr float kGrabFollowLerpRate = 0.35f;
}

Player::Player() :
	cameraTargetHeight_(kCameraTargetY)
{
	//回転の補間速度
	rotateLerpRate_ = kLerpRate;
}

Player::~Player()
{
	//再生中のレーザーサイトを止める
	StopLaserSight();
	StopFootstep();
}

void Player::Init()
{
	//モデルの読み込み
	model_.Load(kModelPath);

	//ピストルの生成
	pPistol_ = std::make_unique<Pistol>();
	pKnife_ = std::make_unique<Knife>();

	pPistol_->Init();
	pPistol_->SetAmmo(param_.maxAmmo, param_.startReserveAmmo);
	pKnife_->Init();

	//持ち主の設定
	pPistol_->SetModelHandle(model_.GetHandle());
	pKnife_->SetModelHandle(model_.GetHandle());
	//銃を持つフレーム番号の設定
	handFrame_ = model_.SearchFrame(L"mixamorig:RightHand");

	//IK用に腰と首のフレームを探す
	spineFrame_ = model_.SearchFrame(L"mixamorig:Spine2");
	neckFrame_ = model_.SearchFrame(L"mixamorig:Neck");

	pPistol_->SetFrameID(handFrame_);
	pKnife_->SetFrameID(handFrame_);

	//レーザーサイトの初期化
	laserSight_.Init();

	//変装の初期化
	pDisguise_ = std::make_unique<Disguise>();
	pDisguise_->Init();
	pDisguise_->SetParam(param_.disguiseTime, param_.disguiseCooldown);

	//足音用に足首のフレームを探す
	leftFootFrame_ = model_.SearchFrame(L"mixamorig:LeftFoot");
	rightFootFrame_ = model_.SearchFrame(L"mixamorig:RightFoot");
	disguiseLeftFootFrame_ = MV1SearchFrame(pDisguise_->GetModelHandle(), L"mixamorig:LeftFoot");
	disguiseRightFootFrame_ = MV1SearchFrame(pDisguise_->GetModelHandle(), L"mixamorig:RightFoot");

	//アニメーションの初期化
	animation_.Init(model_.GetHandle());

	//状態とアニメーション名の紐づけ
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Aim, L"Player|Aim");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Run, L"Player|Run");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::KickApproach, L"Player|Kick_Approach");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Idle, L"Player|Idle");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Standing, L"Player|Standing");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::KnifeAttack1, L"Player|KnifeAttack1");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::KnifeAttack2, L"Player|KnifeAttack2");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Attack, L"Player|Attack");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Damage, L"Player|Damage");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Parry, L"Player|Parry");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Reload, L"Player|Reload");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Kick, L"Player|SpinBackKick");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::PlayerFinish, L"Player|Finisher");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::GrabbedStart, L"Player|Grabbed_Start");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::GrabbedLoop, L"Player|Grabbed_Loop");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::GrabbedKnifeCounter, L"Player|Grabbed_KnifeCounter");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::BossGrabbed, L"Player|BossGrabbed");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::Thrown, L"Player|Thrown");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::ThrownDown, L"Player|ThrownDown");
	animation_.RegisterAnimName(Animation::Animation::AnimationState::ThrownGetUp, L"Player|ThrownGetUp");

	//移動方向で混ぜ合わせるアニメーション
	animation_.RegisterBlendSet(Animation::AnimationState::Walk,
		L"Player|Walk", L"Player|BackWalk", L"Player|LeftWalk", L"Player|RightWalk");
	animation_.RegisterBlendSet(Animation::AnimationState::WalkAim,
		L"Player|WalkAim", L"Player|BackWalkAim", L"Player|LeftAim", L"Player|RightAim");
	animation_.RegisterBlendSet(Animation::AnimationState::WalkReload,
		L"Player|WalkReload", L"Player|BackWalkReload", L"Player|LeftWalkReload", L"Player|RightWalkReload");

	//初期状態としてIdleを再生
	animation_.ChangeState(Animation::AnimationState::Idle);

	//パラメータの初期化
	SetMaxHP(param_.maxHp);
	SetMoveSpeed(param_.moveSpeed);

	//コンポーネントの追加
	AddComponent(std::make_unique<MoveComponent>());
	pMoveComponent_ = GetComponent<MoveComponent>();
	pMoveComponent_->SetUseGravity(true);

	//当たり判定の設定
	SetSide(Side::Player);
	AddComponent(std::make_unique<CapsuleCollider>(param_.colliderRadius, param_.colliderHeight, Vector3(0.0f, param_.colliderCenterY, 0.0f)));

	//ナイフの攻撃コライダーの設定
	attackHitStartTime_ = param_.knifeHitStartFrame;
	attackHitEndTime_ = param_.knifeHitEndFrame;
	attackColliderRadius_ = param_.knifeColliderRadius;
	attackColliderForward_ = param_.knifeColliderForward;
	attackColliderHeight_ = param_.knifeColliderHeight;

	//攻撃コライダーの作成
	CreateAttackCollider();

	//状態遷移の初期化
	auto pSelf = std::static_pointer_cast<Player>(shared_from_this());
	ChangeState(std::make_shared<PlayerStateIdle>(pSelf));
}

void Player::Update()
{
	if (IsDead()) return;

	float deltaTime = GameTime::GetDeltaTime();

	if (!ApplyInputLock())
	{
		//蹴りの入力更新
		UpdateKickInput();

		//パリィの入力更新
		UpdateParryInput();

		//ステートパターンの更新
		UpdateState();
	}

	//変装の更新
	UpdateDisguise();

	//アニメーションの更新
	animation_.Update(deltaTime);

	//攻撃コライダーの更新
	UpdateAttackCollider();

	//構えて歩いているときだけ、歩く方向に応じてモデルの向きをずらす
	float targetYawOffset = 0.0f;
	if (animation_.GetState() == Animation::AnimationState::WalkAim)
	{
		//方向ごとの角度を重みで混ぜる
		targetYawOffset =
			kAimYawOffsetLeft * animation_.GetBlendDirWeight(Animation::BlendDir::Left) +
			kAimYawOffsetRight * animation_.GetBlendDirWeight(Animation::BlendDir::Right) +
			kAimYawOffsetBack * animation_.GetBlendDirWeight(Animation::BlendDir::Back);
	}

	//構え歩きから止まったときなどに急に向きが変わらないよう、少しずつ目標に近づける
	modelYawOffset_ = Vector3::Lerp(modelYawOffset_, targetYawOffset, kAimYawLerpRate);

	//構えているときは狙っている点を求めておく(銃の向きをレイに合わせるため)
	isAimPointValid_ = IsAiming() && isDisplayPistol_ && pCamera_;
	if (isAimPointValid_) aimPoint_ = CalcAimPoint();

	//銃口の位置を今のフレームの姿勢に合わせる
	UpdateWeaponMatrix();

	//レーザーサイトの更新
	UpdateLaserSight();

#ifdef _DEBUG

	//構えている間は毎フレームレイを更新する
	if (IsAiming() && pCamera_ && physics_)
	{
		GetAimRay(rayStart_, rayEnd_);
		auto hitResult = physics_->Raycast(rayStart_, rayEnd_, Side::Player);
		if (hitResult.has_value()) rayEnd_ = hitResult->hitPoint;
		isHitResult_ = hitResult.has_value();
		isHeadHitResult_ = hitResult.has_value() && IsHeadShot(*hitResult);
	}

#endif
}

void Player::Draw()
{
	//透明度の割合
	float rate = CalcOpacityRate();

	rate = Vector3::Lerp(currentOpacity_, rate, 0.3f);

	currentOpacity_ = rate;

	//透明度の設定
	model_.SetOpacity(currentOpacity_);
	pPistol_->SetOpacity(currentOpacity_);
	pKnife_->SetOpacity(currentOpacity_);

	UpdateWeaponMatrix();

	//変装しているかどうかによってプレイヤーの描画を変更
	if (pDisguise_->IsZombieModel())
	{
		//変装中はゾンビのモデルだけを描画し、プレイヤーと武器は描画しない
		pDisguise_->Draw(GetWorldMatrix());
	}
	else
	{
		Character::Draw();

		if (isDisplayPistol_)
		{
			pPistol_->Draw();
			laserSight_.Draw();
		}

		if (!isDisplayPistol_)
		{
			pKnife_->Draw();
		}
	}

#ifdef _DEBUG

	//銃口の位置の確認用
	DebugRenderer& debug = DebugRenderer::GetInstance();
	debug.Sphere(pPistol_->GetMuzzlePos(), 3.0f, GetColor(255, 255, 0), true, DebugCategory::PlayerAim);

	//構えている間はデバッグ用のレイを常に描画する
	if (IsAiming())
	{
		debug.Line(rayStart_, rayEnd_, isHitResult_ ? GetColor(0, 0, 255) : GetColor(255, 0, 0), DebugCategory::PlayerAim);

		if (isHitResult_)
		{
			//頭を狙っているときは黄色、それ以外は赤
			unsigned int hitColor = isHeadHitResult_ ? GetColor(255, 255, 0) : GetColor(255, 0, 0);
			debug.Sphere(rayEnd_, 10.0f, hitColor, true, DebugCategory::PlayerAim, 16);
		}
	}

	//弾数の表示
	debug.Text(GetColor(255, 255, 255), L"弾数:%d/%d  残りの弾数:%d",
		pPistol_->GetAmmo(), pPistol_->GetMaxAmmo(), pPistol_->GetReserveAmmo());
#endif
}

void Player::DrawShadow()
{
	UpdateWeaponMatrix();

	//変装中はゾンビのモデルの影を出す
	if (pDisguise_->IsZombieModel())
	{
		pDisguise_->Draw(GetWorldMatrix());
		return;
	}

	model_.Draw();

	if (isDisplayPistol_)
	{
		pPistol_->Draw();
	}
	else
	{
		pKnife_->Draw();
	}
}

void Player::OnBeforeDraw()
{
	//フレーム番号が入っていない場合は何もしない
	if (spineFrame_ == -1 || neckFrame_ == -1) return;

	//前回の上書きを解除
	MV1ResetFrameUserLocalMatrix(model_.GetHandle(), spineFrame_);
	MV1ResetFrameUserLocalMatrix(model_.GetHandle(), neckFrame_);

	//エイム状態の場合は
	if (IsAiming())
	{
		//腰から回転させる
		RotateToPitch(spineFrame_, pCamera_->GetPitch());
	}
	else//そうでないなら
	{
		//首から回転させる
		RotateToPitch(neckFrame_, pCamera_->GetPitch());
	}
}

void Player::EmitNoise(float radius, NoiseBoard::NoiseType type)
{
	if (!pNoiseBoard_) return;
	pNoiseBoard_->Emit({ GetPos(), radius, type });
}

void Player::UpdateFootstep()
{
	Footstep next = Footstep::None;
	if (std::dynamic_pointer_cast<PlayerStateWalk>(pCurrentState_) ||
		std::dynamic_pointer_cast<PlayerStateZombieWalk>(pCurrentState_) ||
		std::dynamic_pointer_cast<PlayerStateZombieRun>(pCurrentState_))
	{
		next = Footstep::Walk;
	}
	else if (std::dynamic_pointer_cast<PlayerStateRun>(pCurrentState_))
	{
		next = Footstep::Run;
	}

	if (next != footstep_)
	{
		StopFootstep();
		footstep_ = next;
		raisedFoot_ = 0;
	}

	//足が着いた瞬間に1歩ずつ鳴らす
	if (footstep_ != Footstep::None) UpdateStepSound();
}

void Player::UpdateStepSound()
{
	const bool isZombie = IsZombieModel();
	const int handle = isZombie ? pDisguise_->GetModelHandle() : model_.GetHandle();
	const int leftFrame = isZombie ? disguiseLeftFootFrame_ : leftFootFrame_;
	const int rightFrame = isZombie ? disguiseRightFootFrame_ : rightFootFrame_;
	if (leftFrame == -1 || rightFrame == -1) return;

	//左足が右足よりどれだけ高いか
	const float diff = MV1GetFramePosition(handle, leftFrame).y - MV1GetFramePosition(handle, rightFrame).y;

	//片足が上がったら覚え、下りてきたら鳴らす
	if (raisedFoot_ == 0)
	{
		if (diff > kStepRaiseHeight) raisedFoot_ = 1;
		if (diff < -kStepRaiseHeight) raisedFoot_ = -1;
		return;
	}
	if (diff * raisedFoot_ > kStepLandHeight) return;

	raisedFoot_ = 0;
	if (isZombie)
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::ZombieWalk);
	}
	else
	{
		SoundManager::GetInstance().PlaySe(footstep_ == Footstep::Run ? SoundManager::SeType::PlayerRunStep : SoundManager::SeType::PlayerWalk);
	}
}

void Player::StopFootstep()
{
	SoundManager::GetInstance().StopSeHandle(footstepHandle_);
	footstepHandle_ = -1;
	footstep_ = Footstep::None;
}

void Player::OnAttackHit(Character& target)
{
	//蹴りとナイフでダメージを変える
	if (auto* pEnemy = dynamic_cast<EnemyBase*>(&target))
	{
		pEnemy->SetHitType(isKicking_ ? EnemyBase::HitType::Kick : EnemyBase::HitType::Knife);
	}

	target.OnDamage(isKicking_ ? param_.kickDamage : param_.knifeDamage);

	//ナイフが当たったら、敵の胸のあたりにプレイヤーから敵への向きで血を出す
	if (!isKicking_)
	{
		SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::EnemyHit, target.GetPos());
		auto* pHitEnemy = dynamic_cast<EnemyBase*>(&target);
		Vector3 bloodPos = pHitEnemy ? pHitEnemy->GetNeckPos() : target.GetPos();
		if (pHitEnemy) bloodPos.y -= kKnifeBloodDownOffset;
		PlayBloodHit(bloodPos, target.GetPos() - GetPos(), target.GetPos());
	}

	pFinishTarget_ = std::dynamic_pointer_cast<EnemyBase>(target.shared_from_this());

	if (!isKicking_) return;

	//蹴りが当たった音
	EmitNoise(param_.kickNoise, NoiseBoard::NoiseType::Action);

	//蹴りが当たったカメラを揺らす
	SoundManager::GetInstance().PlaySe(SoundManager::SeType::Kick);
	if (pCamera_) pCamera_->Shake(param_.kickShakeTime, param_.kickShakePower);
	GameTime::StartHitStop(param_.kickHitStopTime);

	//蹴りが当たった敵の胸のあたりに衝撃のエフェクトを出す
	auto* pKickedEnemy = dynamic_cast<EnemyBase*>(&target);
	Vector3 kickHitPos = pKickedEnemy ? pKickedEnemy->GetNeckPos() : target.GetPos();
	if (pKickedEnemy) kickHitPos.y -= kKickHitDownOffset;
	EffectManager::GetInstance().Play(EffectManager::EffectType::KickHit, kickHitPos);

	//蹴った敵を吹っ飛ばす
	if (auto* pEnemy = dynamic_cast<EnemyBase*>(&target))
	{
		pEnemy->OnKicked(GetPos(), param_.kickKnockbackSpeed, param_.kickKnockbackTime);
	}
}

bool Player::CanKick() const
{
	//蹴っている途中と変装中は蹴れない
	if (isKicking_ || isFinishing_|| IsZombieModel() || isActionLock_) return false;

	//掴まれている間は蹴れない
	if (IsGrabbed()) return false;

	//怯ませた敵が生きていて、まだ怯んでいるか
	auto pTarget = pTarget_.lock();
	if (!pTarget || pTarget->IsDying() || !pTarget->IsStaggered()) return false;

	//近くにいるか
	//高さは考慮しない
	Vector3 toTarget = pTarget->GetPos() - GetPos();
	toTarget.y = 0.0f;
	return toTarget.LengthSq() <= param_.kickRange * param_.kickRange;
}

bool Player::CanFinish() const
{
	//蹴っている途中と変装中は蹴れない
	if (isKicking_ || isFinishing_ || IsZombieModel() || isActionLock_) return false;

	//掴まれている間はフィニッシュできない
	if (IsGrabbed()) return false;

	//フィニッシュ攻撃された敵が生きていて、まだ怯んでいるか
	auto pTarget = pFinishTarget_.lock();
	if (!pTarget || pTarget->IsDying() || !pTarget->CanBeFinished()) return false;

	//近くにいるか
	//高さは考慮しない
	Vector3 toTarget = pTarget->GetPos() - GetPos();
	toTarget.y = 0.0f;
	return toTarget.LengthSq() <= param_.kickRange * param_.kickRange;
}

bool Player::CanParry() const
{
	//パリィしている途中と変装中はパリィ出来ない
	if (isFinishing_ || IsZombieModel() || isActionLock_) return false;

	//すでに掴まれている場合はパリィ出来ない
	if (IsGrabbed()) return false;

	return true;
}

void Player::StartKick()
{
	isKicking_ = true;
}

bool Player::RunToTarget(const Vector3& targetPos, float stopDistance)
{
	//相手への水平方向のベクトル
	Vector3 toTarget = targetPos - GetPos();
	toTarget.y = 0.0f;

	if (toTarget.LengthSq() <= stopDistance * stopDistance) return true;

	//相手の方を向いて走る
	Vector3 dir = toTarget.Normalize();
	UpdateRotate(DirToYaw(dir));

	Vector3 velocity = GetMoveComponent()->GetVelocity();
	velocity.x = dir.x * GetMoveSpeed() * param_.kickApproachSpeedRate;
	velocity.z = dir.z * GetMoveSpeed() * param_.kickApproachSpeedRate;
	GetMoveComponent()->SetVelocity(velocity);
	return false;
}

void Player::FaceTarget(const Vector3& targetPos)
{
	Vector3 rotate = GetRotate();
	rotate.y = DirToYaw(targetPos - GetPos());
	SetRotate(rotate);
}

void Player::StartKickAttack()
{
	//蹴る相手の方を向く
	if (auto pTarget = pTarget_.lock())
	{
		FaceTarget(pTarget->GetPos());
	}

	//1回の怯みで蹴れるのは1回まで
	pTarget_.reset();

	//蹴りのアニメーションに合わせて当たる時間を変える
	attackHitStartTime_ = param_.kickHitStartFrame;
	attackHitEndTime_ = param_.kickHitEndFrame;

	//攻撃の開始
	StartAttack();
}

void Player::EndKick()
{
	isKicking_ = false;

	//ナイフの当たる時間に戻す
	attackHitStartTime_ = param_.knifeHitStartFrame;
	attackHitEndTime_ = param_.knifeHitEndFrame;

	//攻撃を終わらせる
	EndAttack();
}

void Player::StartFinish()
{
	isFinishing_ = true;
}

std::shared_ptr<EnemyBase> Player::GetFinishTarget() const
{
	return pFinishTarget_.lock();
}

void Player::EndFinish()
{
	isFinishing_ = false;
}

std::shared_ptr<EnemyBase> Player::GetKickTarget() const
{
	return pTarget_.lock();
}

void Player::UpdateKickInput()
{
	if (!Input::GetInstance().IsTriggered("kick")) return;

	auto pSelf = std::static_pointer_cast<Player>(shared_from_this());

	//フィニッシュを優先する
	if (CanFinish())
	{
		ChangeState(std::make_shared<PlayerStateFinish>(pSelf));
		return;
	}

	if (!CanKick()) return;

	ChangeState(std::make_shared<PlayerStateKick>(pSelf));
}

void Player::UpdateParryInput()
{
	if (!Input::GetInstance().IsTriggered("parry")) return;
	if (!CanParry()) return;

	auto pSelf = std::static_pointer_cast<Player>(shared_from_this());
	ChangeState(std::make_shared<PlayerStateParry>(pSelf));
}

void Player::RotateToPitch(int frameIndex, float angle)
{
	//腰のフレーム番号が入っていない場合は何もしない
	if (frameIndex == -1) return;

	//前回の上書きを解除
	MV1ResetFrameUserLocalMatrix(model_.GetHandle(), frameIndex);

	//背骨と親のワールド行列
	MATRIX world = MV1GetFrameLocalWorldMatrix(model_.GetHandle(), frameIndex);
	MATRIX parent = MV1GetFrameLocalWorldMatrix(model_.GetHandle(), MV1GetFrameParent(model_.GetHandle(), frameIndex));

	//背骨のワールド座標
	VECTOR bonePos = VGet(world.m[3][0], world.m[3][1], world.m[3][2]);

	//回転軸はキャラクターの右方向
	VECTOR axis = VNorm(VGet(world.m[0][0], world.m[0][1], world.m[0][2]));

	//「原点に移す → 回す → 元の位置に戻す」でボーンの位置を中心に回転
	MATRIX rot = MGetRotAxis(axis, angle);

	MATRIX newWorld = MMult(MMult(MMult(world, MGetTranslate(VScale(bonePos, -1.0f))), rot), MGetTranslate(bonePos));

	//ワールド座標から親から見たローカル座標に戻す
	MATRIX newLocal = MMult(newWorld, MInverse(parent));

	MV1SetFrameUserLocalMatrix(model_.GetHandle(), frameIndex, newLocal);
}

float Player::CalcOpacityRate()
{
	//噛みつきイベント中は透明にしない
	if (pCamera_->IsEventActive()) return 1.0f;

	float distance = (pCamera_->GetPos() - GetCameraTarget()).Length();

	distance = std::clamp(distance, kMinOpacityDistance, kMaxOpacityDistance);

	float distanceRate = (distance - kMinOpacityDistance) / (kMaxOpacityDistance - kMinOpacityDistance);

	float rate = Vector3::Lerp(kMinOpacityRate, 1.0f, distanceRate);

	return rate;
}

void Player::OnDamage(int damage)
{
	//フィニッシュ攻撃中は何もしない
	if (isFinishing_)return;

	//パリィの受付中ならダメージを受けない
	if (isParryAccept_)
	{
		OnParrySuccess();
		return;
	}

	//被弾中は無敵
	if (isDamaged_) return;

	Character::OnDamage(damage);

	//倒れたとき、掴まれているとき、変装中はのけぞらない
	if (IsDying() || IsGrabbed() || IsZombieModel()) return;

	auto pSelf = std::static_pointer_cast<Player>(shared_from_this());
	ChangeState(std::make_shared<PlayerStateDamage>(pSelf));
}

void Player::OnDeath()
{
	Character::OnDeath();
}

void Player::PlayVoice(SoundManager::VoiceType type) const
{
	if (IsZombieModel()) return;
	SoundManager::GetInstance().PlayVoice(type);
}

void Player::OnParrySuccess()
{
	//1回の受付で成立するのは1回まで
	isParryAccept_ = false;

	PlayVoice(SoundManager::VoiceType::Parry);
	SoundManager::GetInstance().PlaySe(SoundManager::SeType::Parry);

	//ヒットストップ
	GameTime::StartHitStop(kParryHitStopTime);

	//カメラの揺れ
	if (pCamera_) pCamera_->Shake(kParryShakeTime, kParryShakePower);

	//武器を持つ手の位置。見つからない場合は首の位置
	Vector3 pos = (handFrame_ == -1) ? GetNeckPos() : MV1GetFramePosition(model_.GetHandle(), handFrame_);
	EffectManager::GetInstance().Play(EffectManager::EffectType::Parry, pos);
}

void Player::OnAttacked(Character& attacker)
{
	if (IsDead() || IsDying()) return;

	//パリィの受付中なら掴まれない
	if (isParryAccept_)
	{
		OnParrySuccess();
		return;
	}

	//すでに掴まれている場合と、投げ飛ばされている間は何もしない
	if (IsGrabbed() || isActionLock_) return;

	//攻撃してきた相手を覚える
	pGrabber_ = attacker.shared_from_this();

	//掴み状態に遷移(カメラの演出はステートのEnterで始める)
	//ボスは持ち上げて投げる掴み、それ以外は噛みつき
	auto pSelf = std::static_pointer_cast<Player>(shared_from_this());
	auto pEnemy = dynamic_cast<EnemyBase*>(&attacker);
	if (pEnemy && pEnemy->IsBoss())
	{
		ChangeState(std::make_shared<PlayerStateBossGrabbed>(pSelf));
	}
	else
	{
		ChangeState(std::make_shared<PlayerStateGrab>(pSelf));
	}
}

void Player::FollowGrabHand(const Vector3& handPos)
{
	//前のフレームでずらした分を除いた首の位置
	Vector3 neck = GetNeckPos() - drawOffset_;

	//胸のあたりが手にくるようにずらす
	Vector3 chest = neck - Vector3(0.0f, kGrabHandToChestY, 0.0f);
	drawOffset_ = Vector3::Lerp(drawOffset_, handPos - chest, kGrabFollowLerpRate);
}

void Player::OnBossThrown(const Vector3& dir, int damage)
{
	if (!IsGrabbed()) return;

	//見た目で持ち上げていた位置から飛ばすので、ずらしていた分を本当の位置に移す
	SetPos(GetPos() + drawOffset_);
	drawOffset_ = Vector3(0.0f, 0.0f, 0.0f);

	auto pSelf = std::static_pointer_cast<Player>(shared_from_this());
	ChangeState(std::make_shared<PlayerStateThrown>(pSelf, dir, damage));
}

void Player::DebugThrown(const Vector3& dir)
{
	auto pSelf = std::static_pointer_cast<Player>(shared_from_this());
	ChangeState(std::make_shared<PlayerStateThrown>(pSelf, dir, 0));
}

void Player::Shoot()
{
	//カメラが存在しない場合は何もしない
	if (pCamera_ == nullptr) return;

	//弾がない場合は撃たない
	if (!CanShoot()) return;

	//弾を1発消費する
	pPistol_->UseAmmo();
	SoundManager::GetInstance().PlaySe(SoundManager::SeType::Shot);

	//マズルフラッシュの再生
	pPistol_->PlayMuzzleFlash();

	//カメラシェイク
	pCamera_->Shake(0.2f, 3.0f);

	//反動
	pCamera_->AddRecoil(DegToRad(param_.recoilPitchDeg));

	//銃声
	EmitNoise(param_.gunshotNoise, NoiseBoard::NoiseType::Gunshot);

	//レイの始点と終点を取得
	GetAimRay(rayStart_, rayEnd_);

	//レイキャストを行い、当たった場合は弾を生成する
	auto hitResult = physics_->Raycast(rayStart_, rayEnd_, Side::Player);

	//レイの終点を保存
	//当たった場合はヒットした場所当たらない場合はもともとの終点を保存
	rayEnd_ = hitResult.has_value() ? hitResult->hitPoint : rayEnd_;
	isHitResult_ = hitResult.has_value();
	isHeadHitResult_ = hitResult.has_value() && IsHeadShot(*hitResult);

	//当たらなかった場合は何もしない
	if (!hitResult.has_value())return;

	//敵でない場合は着弾のエフェクトだけ出す
	if (hitResult->pOther->GetSide() != Side::Enemy)
	{
		EffectManager::GetInstance().Play(EffectManager::EffectType::BulletImpact, hitResult->hitPoint);
		return;
	}

	//キャラクター型に変換
	auto* pCharacter = dynamic_cast<Character*>(hitResult->pOther);

	//変換できない場合は何もしない
	if (!pCharacter)return;

	//ダメージを与える
	if (auto* pEnemy = dynamic_cast<EnemyBase*>(pCharacter))
	{
		pEnemy->SetHitType(isHeadHitResult_ ? EnemyBase::HitType::HeadShot : EnemyBase::HitType::Shot);
	}
	pCharacter->OnDamage(param_.shotDamage);

	//ボスはダウンしたときだけ鳴らす
	auto* pHitEnemy = dynamic_cast<EnemyBase*>(pCharacter);
	if (!pHitEnemy || !pHitEnemy->IsBoss())
	{
		SoundManager::GetInstance().PlaySe3D(isHeadHitResult_ ? SoundManager::SeType::HeadShot : SoundManager::SeType::EnemyHit, hitResult->hitPoint);
	}

	//当たった位置に弾の進む向きへ血を出す
	PlayBloodHit(hitResult->hitPoint, rayEnd_ - rayStart_, pCharacter->GetPos(), isHeadHitResult_ ? EffectManager::EffectType::HeadShotBlood : EffectManager::EffectType::BloodHit);

	pFinishTarget_ = std::dynamic_pointer_cast<EnemyBase>(pCharacter->shared_from_this());

	//ヘッドショットなら怯ませて、蹴りの相手として覚えておく
	if (isHeadHitResult_ && !pCharacter->IsDying())
	{
		if (auto* pEnemy = dynamic_cast<EnemyBase*>(pCharacter))
		{
			pEnemy->Stagger();
			pTarget_ = std::static_pointer_cast<EnemyBase>(pEnemy->shared_from_this());
		}
	}
}

void Player::AddReserveAmmo(int ammo)
{
	pPistol_->AddReserveAmmo(ammo);
}

int Player::GetTotalAmmo() const
{
	return pPistol_->GetAmmo() + pPistol_->GetReserveAmmo();
}

void Player::SetTotalAmmo(int totalAmmo)
{
	pPistol_->SetTotalAmmo(param_.maxAmmo, totalAmmo);
}

Vector3 Player::GetCameraTarget() const
{
	Vector3 target = pos_;
	target.y += cameraTargetHeight_;
	return target;
}

Vector3 Player::GetNeckPos() const
{
	if (neckFrame_ == -1) return GetCameraTarget();

	return MV1GetFramePosition(model_.GetHandle(), neckFrame_);
}

void Player::PlayKnifeBlood(const Vector3& pos, const Vector3& dir, const Vector3& footPos)
{
	if (!pKnife_) return;

	pKnife_->PlayBloodEffect(pos, Vector3(0.0f, atan2f(dir.x, dir.z), 0.0f));
	PlayBloodFloor(footPos, dir);
}

void Player::PlayBloodFloor(const Vector3& footPos, const Vector3& dir) const
{
	if (!isBloodFloorEnabled_) return;

	//飛んだ向きに小さな血だまりが続くよう回す
	EffectManager::GetInstance().Play(EffectManager::EffectType::BloodFloor, footPos, Vector3(0.0f, atan2f(dir.x, dir.z), 0.0f));
}

void Player::PlayBloodHit(const Vector3& pos, const Vector3& dir, const Vector3& footPos, EffectManager::EffectType type)
{
	//エフェクトの+Zが攻撃の進む向きになるようY軸で回す
	float rotY = atan2f(dir.x, dir.z);
	EffectManager::GetInstance().Play(type, pos, Vector3(0.0f, rotY, 0.0f));
	PlayBloodFloor(footPos, dir);
}

void Player::PlayPlayerBlood()
{
	//背中側へ血を出す
	EffectManager::GetInstance().Play(EffectManager::EffectType::PlayerBlood, GetNeckPos(), Vector3(0.0f, rotate_.y, 0.0f));
	PlayBloodFloor(GetPos(), -GetForwardVec());
}

bool Player::CanShoot()const
{
	return pPistol_ && pPistol_->CanShoot();
}

bool Player::CanReload()const
{
	return pPistol_ && pPistol_->CanReload();
}

void Player::Reload()
{
	if (!pPistol_) return;

	pPistol_->Reload();
}

bool Player::IsAiming()const
{
	//変装中は構えられない
	if (pDisguise_ && pDisguise_->IsZombieModel()) return false;

	//入力を止めている間は構えない
	if (isInputLock_) return false;

	return Input::GetInstance().IsPressed("aim");
}

bool Player::IsZombieRunning() const
{
	return pCurrentState_ && dynamic_cast<PlayerStateZombieRun*>(pCurrentState_.get()) != nullptr;
}

Animation& Player::GetCurrentAnimation()
{
	//変装中はゾンビのアニメーションを操作する
	if (pDisguise_ && pDisguise_->IsZombieModel()) return pDisguise_->GetAnimation();

	return animation_;
}

const Animation& Player::GetCurrentAnimation() const
{
	if (pDisguise_ && pDisguise_->IsZombieModel()) return pDisguise_->GetAnimation();

	return animation_;
}

void Player::UpdateDisguise()
{
	//disguiseボタンが押されたら
	//変装の更新より先に使うことで、押したフレームのうちに見た目が切り替わる
	//変装できないエリアや操作を止めている間は押しても変装しない
	if (Input::GetInstance().IsTriggered("disguise") && !isDisguiseBlocked_ && !isInputLock_)
	{
		//変装の使用
		pDisguise_->UseDisguise();
	}

	//変装の更新
	pDisguise_->Update(GetPos());

	auto pSelf = std::static_pointer_cast<Player>(shared_from_this());

	if (pDisguise_->IsStarted())
	{
		//ゾンビの攻撃アニメーションに合わせて当たる時間を変える
		attackHitStartTime_ = param_.zombieHitStartFrame;
		attackHitEndTime_ = param_.zombieHitEndFrame;

		//変装中のステートに切り替える
		ChangeState(std::make_shared<PlayerStateZombieIdle>(pSelf), true);
	}
	else if (pDisguise_->IsEnded())
	{
		//ナイフの当たる時間に戻す
		attackHitStartTime_ = param_.knifeHitStartFrame;
		attackHitEndTime_ = param_.knifeHitEndFrame;

		//通常のステートに戻す
		ChangeState(std::make_shared<PlayerStateIdle>(pSelf), true);
	}
}

bool Player::ApplyInputLock()
{
	if (!isInputLock_) return false;

	//歩く・走る・構えるだけ止める
	const bool isFree =
		std::dynamic_pointer_cast<PlayerStateIdle>(pCurrentState_) ||
		std::dynamic_pointer_cast<PlayerStateWalk>(pCurrentState_) ||
		std::dynamic_pointer_cast<PlayerStateRun>(pCurrentState_) ||
		std::dynamic_pointer_cast<PlayerStateAim>(pCurrentState_) ||
		std::dynamic_pointer_cast<PlayerStateZombieIdle>(pCurrentState_) ||
		std::dynamic_pointer_cast<PlayerStateZombieWalk>(pCurrentState_) ||
		std::dynamic_pointer_cast<PlayerStateZombieRun>(pCurrentState_);
	if (!isFree) return false;

	StopMove();

	auto pSelf = std::static_pointer_cast<Player>(shared_from_this());
	if (IsZombieModel())
	{
		ChangeState(std::make_shared<PlayerStateZombieIdle>(pSelf));
	}
	else
	{
		ChangeState(std::make_shared<PlayerStateIdle>(pSelf));
	}
	return true;
}

void Player::UpdateWeaponMatrix()
{
	ApplyModelMatrix();
	if (pCamera_) OnBeforeDraw();
	pPistol_->UpdateMatrix();
	pKnife_->UpdateMatrix();

	//構えているときは銃身を狙っている点へ向け、アニメーションの銃の向きとレーザーを揃える
	if (isAimPointValid_ && IsAiming()) pPistol_->AimAt(aimPoint_, kMaxGunAimAngle);
}

void Player::UpdateLaserSight()
{
	//銃を構えていないときはレーザーを消す
	if (!IsAiming() || !isDisplayPistol_ || !pCamera_ || !physics_)
	{
		StopLaserSight();
		return;
	}

	//銃口からのレイ
	Vector3 start, end;
	GetAimRay(start, end);
	auto hitResult = physics_->Raycast(start, end, Side::Player);
	bool isHit = hitResult.has_value();
	if (isHit) end = hitResult->hitPoint;

	laserSight_.Update(start, end, isHit, pCamera_->GetPos());
}

void Player::StopLaserSight()
{
	laserSight_.Stop();
}

Vector3 Player::CalcAimPoint() const
{
	//カメラの向き
	Vector3 cameraStart = pCamera_->GetPos();
	Vector3 cameraDir = (pCamera_->GetCameraTarget() - cameraStart).Normalize();

	//カメラから画面中央に向かってレイを飛ばす
	Vector3 aimPoint = cameraStart + cameraDir * param_.shootRange;
	if (physics_)
	{
		auto hitResult = physics_->Raycast(cameraStart, aimPoint, Side::Player);

		//当たった場合はその点を狙っている点とする
		if (hitResult.has_value()) aimPoint = hitResult->hitPoint;
	}

	return aimPoint;
}

void Player::GetAimRay(Vector3& start, Vector3& end) const
{
	//カメラの向き
	Vector3 cameraStart = pCamera_->GetPos();
	Vector3 cameraDir = (pCamera_->GetCameraTarget() - cameraStart).Normalize();

	//1段階目:カメラから画面中央に向かってレイを飛ばし、狙っている点を求める
	Vector3 aimPoint = CalcAimPoint();

	//2段階目:銃口から狙っている点に向かうレイを作る
	Vector3 muzzlePos = pPistol_ ? pPistol_->GetMuzzlePos() : cameraStart;
	Vector3 toAim = aimPoint - muzzlePos;

	//銃口と狙っている点が近すぎる場合はカメラの向きを使う
	Vector3 shootDir = (toAim.LengthSq() > kMinAimDistance * kMinAimDistance) ? toAim.Normalize() : cameraDir;

	//狙っている点の表面でぎりぎりにならないよう射程の長さまで伸ばす
	start = muzzlePos;
	end = muzzlePos + shootDir * param_.shootRange;
}

const wchar_t* Player::GetModelPath()
{
	return kModelPath;
}
