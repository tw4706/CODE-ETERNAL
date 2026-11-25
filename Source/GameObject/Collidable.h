#pragma once
#include "Component/Collider.h"
#include "GameObject.h"
#include "HitCheck.h"
#include <vector>
#include <memory>

class Collidable :public GameObject
{
public:

	//どっちのものかタグ
	//敵|味方|どっちも|どちらでもない
	enum class Side
	{
		None,
		Player,
		Enemy,
		Neutral,
	};

	Collidable();
	virtual ~Collidable();

	/// <summary>
	/// 全コライダーの更新
	/// </summary>
	void UpdateColliders();

	/// <summary>
	/// このオブジェクトが持つ全コライダーの取得
	/// </summary>
	/// <returns>コライダーのポインタのリスト</returns>
	std::vector<Collider*> GetColliders() const;

	Side GetSide() const { return side_; }
	void SetSide(Side side) { side_ = side; }

	bool IsStatic() const { return isStatic_; }
	void SetIsStatic(bool isStatic) { isStatic_ = isStatic; }

	/// <summary>
	/// 衝突時処理
	/// </summary>
	/// <param name="other">衝突した相手</param>
	/// <param name="myCollider">自分側の衝突したコライダー</param>
	/// <param name="otherCollider">相手側の衝突したコライダー</param>
	/// <param name="hitInfo">自分から見た衝突情報</param>
	virtual void OnCollision(Collidable& other, Collider& myCollider, Collider& otherCollider, const HitInfo& hitInfo) {}

protected:
	bool isStatic_ = false;//動かないオブジェクトかどうか

	Side side_ = Side::None;
};

