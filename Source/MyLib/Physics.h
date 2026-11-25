#pragma once
#include"Collidable.h"
#include <memory>
#include <vector>
#include <unordered_set>
#include <optional>
#include "HitCheck.h"

class Collider;
//登録されたCollidable同士の当たり判定を行うクラス
class Physics
{
public:

	/// <summary>
	/// 当たった結果を持つ構造体
	/// </summary>
	struct HitResult
	{
		//当たった相手
		Collidable* pOther = nullptr;

		//当たった点
		Vector3 hitPoint;

		//始点からの距離
		float distance = 0.0f;

		//当たったコライダー(同じ相手の体と頭などを区別するため)
		const Collider* pCollider = nullptr;
	};

	/// <summary>
	/// 当たり判定の対象として登録
	/// </summary>
	/// <param name="collidable">登録するオブジェクト</param>
	void Entry(const std::shared_ptr<Collidable>& collidable);

	/// <summary>
	/// 当たり判定の対象から解除
	/// </summary>
	/// <param name="collidable">解除するオブジェクト</param>
	void Exit(const std::shared_ptr<Collidable>& collidable);

	/// <summary>
	/// 全コライダーの更新と当たり判定
	/// </summary>
	void Update();

	/// <summary>
	/// コライダーのデバッグ描画
	/// </summary>
	void DebugDraw() const;

	/// <summary>
	/// レイキャスト判定
	/// </summary>
	/// <param name="start">レイの始点</param>
	/// <param name="end">レイの終点</param>
	/// <param name="ignoreSide">無視する陣営</param>
	/// <returns>当たった場合はHitResult、当たらなかった場合はstd::nullopt</returns>
	std::optional<HitResult> Raycast(const Vector3& start, const Vector3& end, Collidable::Side ignoreSide) const;
private:
	/// <summary>
	/// コライダーの種類に応じて当たり判定を行う
	/// </summary>
	/// <returns>当たっていればaから見た衝突情報(HitInfo)、当たっていなければstd::nullopt(空)を返す</returns>
	static std::optional<HitInfo> CheckHit(const Collider& a, const Collider& b);

private:
	//登録されたオブジェクト
	std::vector<std::weak_ptr<Collidable>> collidables_;

	//このフレームで当たったコライダー(デバッグ描画用)
	std::unordered_set<const Collider*> hitColliders_;
};

