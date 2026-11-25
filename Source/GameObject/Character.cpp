#include "Character.h"
#include "Angle.h"
#include "StateBase.h"
#include "Collider/SphereCollider.h"
#include "Stage/ThrowObject.h"
#include <algorithm>
#include <cmath>
#include <typeinfo>

Character::Character()
{
}

Character::~Character()
{
}

void Character::Draw()
{
	ApplyModelMatrix();

	OnBeforeDraw();

	model_.Draw();
}

void Character::ApplyModelMatrix()
{
	//ワールド行列の設定
	model_.SetMatrix(Matrix4x4::RotateY(modelYawOffset_) * GetWorldMatrix() * Matrix4x4::Translate(drawOffset_.x, drawOffset_.y, drawOffset_.z));
}

void Character::OnCollision(Collidable& other, Collider& colliderA, Collider& colliderB, const HitInfo& hitInfo)
{
	//自分の攻撃コライダーが当たった場合は攻撃の処理だけ行う
	if (pAttackCollider_ && &colliderA == pAttackCollider_)
	{
		HandleAttackHit(other, colliderB);
		return;
	}

	//相手のコライダーがトリガーの場合は何もしない
	if (colliderA.IsTrigger() || colliderB.IsTrigger())return;

	//床に当たっていなければ何もしない
	if (!hitInfo.isFloorHit)return;

	//接地判定を有効
	pMoveComponent_->SetGrounded(true);

	//速度の取得
	Vector3 velocity = pMoveComponent_->GetVelocity();

	//速度が一定以下の場合0にする
	if (velocity.y < 0.0f)
	{
		velocity.y = 0.0f;
	}

	//速度の設定
	pMoveComponent_->SetVelocity(velocity);
}

void Character::OnDamage(int damage)
{
	//すでに死んでいか死亡演出中の場合は何もしない
	if (IsDead() || IsDying()) return;

	hp_ -= damage;

	//max関数はhp_ と0を比較し大きい方をhp_に代入する関数
	hp_ = max(hp_, 0);

	if (hp_ <= 0)
	{
		OnDeath();
	}
}

void Character::OnDeath()
{
	Death();
}

void Character::SetMaxHP(int maxHp)
{
	maxHp_ = maxHp;
	hp_ = maxHp;
}

void Character::Heal(int hp)
{
	hp_ = (std::min)(hp_ + hp, maxHp_);
}

void Character::SetHP(int hp)
{
	hp_ = std::clamp(hp, 0, maxHp_);
}

void Character::UpdateRotate(float targetAngle)
{
	//現在の角度から次の角度へ線形補間
	float diff = WrapAngle(targetAngle - rotate_.y);

	rotate_.y += diff * rotateLerpRate_;
}

Vector3 Character::GetForwardVec() const
{
	return Vector3{ -sinf(rotate_.y), 0.0f, -cosf(rotate_.y) };
}

float Character::DirToYaw(const Vector3& dir)
{
	return std::atan2(-dir.x, -dir.z);
}

void Character::StopMove()
{
	if (!pMoveComponent_) return;

	Vector3 velocity = pMoveComponent_->GetVelocity();
	velocity.x = 0.0f;
	velocity.z = 0.0f;
	pMoveComponent_->SetVelocity(velocity);
}

void Character::StartAttack()
{
	isAttacking_ = true;

	//まだ誰にも当てていない状態に戻す
	hitTargets_.clear();
}

void Character::EndAttack()
{
	isAttacking_ = false;

	//攻撃が途中で中断されたときに有効のまま残らないよう、ここでも無効にする
	if (pAttackCollider_) pAttackCollider_->SetIsEnabled(false);
}

void Character::CreateAttackCollider()
{
	//トリガーなので押し出しはせず、当たったことの通知だけ受け取る
	//位置はUpdateAttackColliderで毎フレーム直接指定する
	auto pAttackCollider = std::make_unique<SphereCollider>(attackColliderRadius_);
	pAttackCollider->SetIsTrigger(true);
	pAttackCollider->SetIsEnabled(false);

	//弾や視線のレイが攻撃判定に当たらないようにする
	pAttackCollider->SetIsRaycastTarget(false);

	//攻撃判定どうしが当たってもダメージにしない
	pAttackCollider->SetIsAttackTarget(false);
	pAttackCollider->SetUseWorldPos(true);
	pAttackCollider_ = pAttackCollider.get();
	AddComponent(std::move(pAttackCollider));
}

void Character::UpdateAttackCollider()
{
	if (!pAttackCollider_) return;

	//攻撃中で、アニメーションが当たる時間の間だけ有効にする
	float animTime = GetAnimTime();
	bool isActive = isAttacking_ && animTime >= attackHitStartTime_ && animTime <= attackHitEndTime_;
	pAttackCollider_->SetIsEnabled(isActive);
	if (!isActive) return;

	//正面に置く
	Vector3 center = GetPos() + GetForwardVec() * attackColliderForward_;
	center.y += attackColliderHeight_;
	pAttackCollider_->SetPos(center);
}

void Character::HandleAttackHit(Collidable& other, Collider& otherCollider)
{
	//攻撃を受ける判定にだけ当てる
	if (!otherCollider.IsAttackTarget()) return;

	//投げられる物は中立でも当てる
	auto* pObject = dynamic_cast<ThrowObject*>(&other);

	//味方とステージなどの中立には当てない
	if (!pObject && (other.GetSide() == GetSide() || other.GetSide() == Side::Neutral)) return;

	//キャラクターと物以外には当てない
	auto* pTarget = dynamic_cast<Character*>(&other);
	if (!pObject && !pTarget) return;

	//今回の攻撃ですでに当てた相手には当てない
	if (std::find(hitTargets_.begin(), hitTargets_.end(), &other) != hitTargets_.end()) return;
	hitTargets_.push_back(&other);

	if (pObject)
	{
		OnAttackHitObject(*pObject);
		return;
	}

	OnAttackHit(*pTarget);
}

void Character::ChangeState(std::shared_ptr<StateBase> nextState, bool forceRestart)
{
	//同じ種類のステートへの遷移は無視する
	//(BTから毎フレーム同じ指示が来てもEnterがやり直されないように)
	if (!forceRestart && pCurrentState_ && nextState)
	{
		const StateBase& current = *pCurrentState_;
		const StateBase& next = *nextState;
		if (typeid(current) == typeid(next)) return;
	}

	if (pCurrentState_) pCurrentState_->Exit();
	pCurrentState_ = nextState;
	if (pCurrentState_) pCurrentState_->Enter();
}

void Character::UpdateState()
{
	//Update内でChangeStateされても実行中のステートが破棄されないようコピーで保持
	auto state = pCurrentState_;
	if (state) state->Update();
}
