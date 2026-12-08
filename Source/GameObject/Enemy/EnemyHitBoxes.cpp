#include "EnemyHitBoxes.h"
#include "GameObject.h"
#include "Model.h"
#include "Collider/SphereCollider.h"
#include "Collider/CapsuleCollider.h"
#include <DxLib.h>
#include <cassert>
#include <memory>

namespace
{
	//頭と首のフレームの名前
	const wchar_t* const kHeadFrameName = L"mixamorig:Head";
	const wchar_t* const kNeckFrameName = L"mixamorig:Neck";

	//左手のフレームの名前
	const wchar_t* const kLeftHandFrameName = L"mixamorig:LeftHand";
	const wchar_t* const kLeftArmFrameName = L"mixamorig:LeftArm";

	//右手のフレームの名前
	const wchar_t* const kRightHandFrameName = L"mixamorig:RightHand";
	const wchar_t* const kRightArmFrameName = L"mixamorig:RightArm";

	//左脚のフレームの名前(付け根と足首)
	const wchar_t* const kLeftUpLegFrameName = L"mixamorig:LeftUpLeg";
	const wchar_t* const kLeftFootFrameName = L"mixamorig:LeftFoot";

	//右脚のフレームの名前(付け根と足首)
	const wchar_t* const kRightUpLegFrameName = L"mixamorig:RightUpLeg";
	const wchar_t* const kRightFootFrameName = L"mixamorig:RightFoot";

	//部位ごとの判定の半径
	constexpr float kBodyColliderRadius = 15.0f;
	constexpr float kArmColliderRadius = 5.0f;
	constexpr float kLegColliderRadius = 8.0f;

	/// <summary>
	/// 部位ごとの判定を作る
	/// </summary>
	/// <param name="radius">半径</param>
	std::unique_ptr<CapsuleCollider> CreatePartCollider(float radius)
	{
		auto pCollider = std::make_unique<CapsuleCollider>(radius, 0.0f, Vector3());
		pCollider->SetIsTrigger(true);
		pCollider->SetIsRaycastTarget(true);
		pCollider->SetIsAttackTarget(true);
		pCollider->SetUseWorldPos(true);
		return pCollider;
	}

	/// <summary>
	/// 部位のコライダーを作って持ち主に登録する
	/// </summary>
	CapsuleCollider* AddPartCollider(GameObject& owner, float radius)
	{
		auto pCollider = CreatePartCollider(radius);
		CapsuleCollider* pPartCollider = pCollider.get();
		owner.AddComponent(std::move(pCollider));
		return pPartCollider;
	}
}

void EnemyHitBoxes::Create(GameObject& owner, const Model& model, float headRadius, float bodyRadiusScale)
{
	CreateHead(owner, model, headRadius);
	CreateBody(owner, model, bodyRadiusScale);
}

void EnemyHitBoxes::Update(int modelHandle, bool isEnabled)
{
	UpdateHead(modelHandle, isEnabled);
	UpdateBody(modelHandle, isEnabled);
}

bool EnemyHitBoxes::IsHead(const Collider* pCollider) const
{
	return pHead_ && pCollider == pHead_;
}

Vector3 EnemyHitBoxes::GetHeadPos() const
{
	if (!pHead_) return Vector3();

	return pHead_->GetPos();
}

void EnemyHitBoxes::CreateHead(GameObject& owner, const Model& model, float headRadius)
{
	headFrame_ = model.SearchFrame(kHeadFrameName);
	assert(headFrame_ != -1 && "頭のフレームが見つかりません");
	if (headFrame_ == -1) return;

	//トリガーだがレイキャストの対象にして、弾が当たるようにする
	auto pHead = std::make_unique<SphereCollider>(headRadius);
	pHead->SetIsTrigger(true);
	pHead->SetIsRaycastTarget(true);
	pHead->SetUseWorldPos(true);
	pHead_ = pHead.get();
	owner.AddComponent(std::move(pHead));
}

void EnemyHitBoxes::CreateBody(GameObject& owner, const Model& model, float radiusScale)
{
	//体の各部位のフレームを探す
	neckFrame_ = model.SearchFrame(kNeckFrameName);
	assert(neckFrame_ != -1 && "首のフレームが見つかりません");
	if (neckFrame_ == -1) return;

	leftArmFrame_ = model.SearchFrame(kLeftArmFrameName);
	assert(leftArmFrame_ != -1 && "左腕のフレームが見つかりません");
	if (leftArmFrame_ == -1) return;

	rightArmFrame_ = model.SearchFrame(kRightArmFrameName);
	assert(rightArmFrame_ != -1 && "右腕のフレームが見つかりません");
	if (rightArmFrame_ == -1) return;

	leftHandFrame_ = model.SearchFrame(kLeftHandFrameName);
	assert(leftHandFrame_ != -1 && "左手のフレームが見つかりません");
	if (leftHandFrame_ == -1) return;

	rightHandFrame_ = model.SearchFrame(kRightHandFrameName);
	assert(rightHandFrame_ != -1 && "右手のフレームが見つかりません");
	if (rightHandFrame_ == -1) return;

	leftUpLegFrame_ = model.SearchFrame(kLeftUpLegFrameName);
	assert(leftUpLegFrame_ != -1 && "左脚の付け根のフレームが見つかりません");
	if (leftUpLegFrame_ == -1) return;

	rightUpLegFrame_ = model.SearchFrame(kRightUpLegFrameName);
	assert(rightUpLegFrame_ != -1 && "右脚の付け根のフレームが見つかりません");
	if (rightUpLegFrame_ == -1) return;

	leftFootFrame_ = model.SearchFrame(kLeftFootFrameName);
	assert(leftFootFrame_ != -1 && "左足首のフレームが見つかりません");
	if (leftFootFrame_ == -1) return;

	rightFootFrame_ = model.SearchFrame(kRightFootFrameName);
	assert(rightFootFrame_ != -1 && "右足首のフレームが見つかりません");
	if (rightFootFrame_ == -1) return;

	//大きい敵は倍率を上げて判定を太くする
	pBody_ = AddPartCollider(owner, kBodyColliderRadius * radiusScale);
	pLeftArm_ = AddPartCollider(owner, kArmColliderRadius * radiusScale);
	pRightArm_ = AddPartCollider(owner, kArmColliderRadius * radiusScale);
	pLeftLeg_ = AddPartCollider(owner, kLegColliderRadius * radiusScale);
	pRightLeg_ = AddPartCollider(owner, kLegColliderRadius * radiusScale);
}

void EnemyHitBoxes::UpdateHead(int modelHandle, bool isEnabled)
{
	if (!pHead_ || headFrame_ == -1) return;

	pHead_->SetIsEnabled(isEnabled);

	//モデルの行列は描画時に設定しているので、1フレーム前の位置になる
	pHead_->SetPos(MV1GetFramePosition(modelHandle, headFrame_));
}

void EnemyHitBoxes::UpdateBody(int modelHandle, bool isEnabled)
{
	if (!pBody_) return;

	pBody_->SetIsEnabled(isEnabled);
	pLeftArm_->SetIsEnabled(isEnabled);
	pRightArm_->SetIsEnabled(isEnabled);
	pLeftLeg_->SetIsEnabled(isEnabled);
	pRightLeg_->SetIsEnabled(isEnabled);

	//各部位のフレーム位置を取得
	Vector3 neck = MV1GetFramePosition(modelHandle, neckFrame_);
	Vector3 leftUpLeg = MV1GetFramePosition(modelHandle, leftUpLegFrame_);
	Vector3 rightUpLeg = MV1GetFramePosition(modelHandle, rightUpLegFrame_);
	Vector3 leftFoot = MV1GetFramePosition(modelHandle, leftFootFrame_);
	Vector3 rightFoot = MV1GetFramePosition(modelHandle, rightFootFrame_);
	Vector3 leftArm = MV1GetFramePosition(modelHandle, leftArmFrame_);
	Vector3 leftHand = MV1GetFramePosition(modelHandle, leftHandFrame_);
	Vector3 rightArm = MV1GetFramePosition(modelHandle, rightArmFrame_);
	Vector3 rightHand = MV1GetFramePosition(modelHandle, rightHandFrame_);

	//胴は両脚の付け根の中点から首まで
	Vector3 hipCenter = (leftUpLeg + rightUpLeg) / 2.0f;
	pBody_->SetWorldPos(hipCenter, neck);

	pLeftArm_->SetWorldPos(leftArm, leftHand);
	pRightArm_->SetWorldPos(rightArm, rightHand);

	pLeftLeg_->SetWorldPos(leftUpLeg, leftFoot);
	pRightLeg_->SetWorldPos(rightUpLeg, rightFoot);
}
