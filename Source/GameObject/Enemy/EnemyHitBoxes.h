#pragma once
#include "Vector3.h"

class GameObject;
class Model;
class Collider;
class SphereCollider;
class CapsuleCollider;

/// <summary>
/// 敵の部位ごとの当たり判定(頭・胴・腕・脚)
/// </summary>
class EnemyHitBoxes
{
public:
	/// <summary>
	/// フレームを探してコライダーを作り、持ち主に登録する
	/// </summary>
	/// <param name="owner">コライダーを持たせる敵</param>
	/// <param name="model">敵のモデル</param>
	/// <param name="headRadius">頭の判定の半径</param>
	/// <param name="bodyRadiusScale">胴・腕・脚の判定の半径の倍率</param>
	void Create(GameObject& owner, const Model& model, float headRadius, float bodyRadiusScale);

	/// <summary>
	/// モデルのフレーム位置に合わせる
	/// </summary>
	/// <param name="modelHandle">敵のモデルハンドル</param>
	/// <param name="isEnabled">当たるかどうか</param>
	void Update(int modelHandle, bool isEnabled);

	/// <summary>
	/// 頭のコライダーかどうか
	/// </summary>
	bool IsHead(const Collider* pCollider) const;

	/// <summary>
	/// 頭のコライダーがあるかどうか
	/// </summary>
	bool HasHead() const { return pHead_ != nullptr; }

	/// <summary>
	/// 頭のコライダーの位置
	/// </summary>
	Vector3 GetHeadPos() const;

	int GetHeadFrame() const { return headFrame_; }
	int GetNeckFrame() const { return neckFrame_; }

private:
	void CreateHead(GameObject& owner, const Model& model, float headRadius);
	void CreateBody(GameObject& owner, const Model& model, float radiusScale);
	void UpdateHead(int modelHandle, bool isEnabled);
	void UpdateBody(int modelHandle, bool isEnabled);

	//頭と首のフレーム番号
	int headFrame_ = -1;
	int neckFrame_ = -1;

	//左腕のフレーム番号
	int leftArmFrame_ = -1;
	int leftHandFrame_ = -1;

	//右腕のフレーム番号
	int rightArmFrame_ = -1;
	int rightHandFrame_ = -1;

	//左脚のフレーム番号
	int leftUpLegFrame_ = -1;
	int leftFootFrame_ = -1;

	//右脚のフレーム番号
	int rightUpLegFrame_ = -1;
	int rightFootFrame_ = -1;

	//頭のコライダー
	SphereCollider* pHead_ = nullptr;

	//胴のコライダー
	CapsuleCollider* pBody_ = nullptr;

	//腕のコライダー
	CapsuleCollider* pLeftArm_ = nullptr;
	CapsuleCollider* pRightArm_ = nullptr;

	//脚のコライダー
	CapsuleCollider* pLeftLeg_ = nullptr;
	CapsuleCollider* pRightLeg_ = nullptr;
};
