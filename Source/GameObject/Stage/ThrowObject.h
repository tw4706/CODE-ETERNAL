#pragma once
#include "Collidable.h"
#include "Model.h"
#include <memory>
#include <string>

class CapsuleCollider;
class Character;

class ThrowObject :public Collidable
{
public:
	/// <summary>
	/// 種類ごとのモデルのパス(先読み用。知らない種類はnullptr)
	/// </summary>
	static const wchar_t* GetModelPath(const std::string& type);

	ThrowObject(const std::string& type, bool isRotated);
	virtual~ThrowObject();

	void Init()override;
	void Update()override;
	void Draw()override;

	/// <summary>
	/// 着地できる範囲を設定する
	/// </summary>
	/// <param name="min">範囲の最小の座標</param>
	/// <param name="max">範囲の最大の座標</param>
	void SetLandArea(const Vector3& min, const Vector3& max);

	/// <summary>
	/// 着地点へ向けて物を飛ばす
	/// </summary>
	/// <param name="targetPos">着地点</param>
	/// <param name="pTarget">着地の瞬間に重なっていたらダメージを受ける相手</param>
	/// <param name="damage">着地のダメージ量</param>
	void Launch(const Vector3& targetPos, const std::weak_ptr<Character>& pTarget, int damage);

	/// <summary>
	/// 線分がこの物に当たるかどうか
	/// </summary>
	/// <param name="start"></param>
	/// <param name="end"></param>
	/// <param name="margin"></param>
	/// <returns></returns>
	bool IsBlocking(const Vector3& start, const Vector3& end, float margin) const;

	/// <summary>
	/// 指定した位置から物までの水平な距離
	/// </summary>
	/// <param name="pos"></param>
	/// <returns></returns>
	float GetDistance(const Vector3& pos) const;

private:

	/// <summary>
	/// 着地して止まる
	/// </summary>
	void Land();

	/// <summary>
	/// 着地点の予測線を描く
	/// </summary>
	void DrawLandMarker() const;

	/// <summary>
	/// 物の長い向き(水平)の取得
	/// </summary>
	Vector3 GetLongAxis() const;

private:

	//物の種類
	std::string type_;

	//90度回して置くかどうか
	bool isRotated_ = false;

	//飛んでいる最中かどうか
	bool isFlying_ = false;

	//飛び始めてからの時間
	float flyTime_ = 0.0f;

	//飛び始めた位置
	Vector3 startPos_ = { 0.0f,0.0f,0.0f };

	//着地点
	Vector3 targetPos_ = { 0.0f,0.0f,0.0f };

	//着地できる範囲
	Vector3 landAreaMin_ = { 0.0f,0.0f,0.0f };
	Vector3 landAreaMax_ = { 0.0f,0.0f,0.0f };

	//上から見た大きさの半分(長い向きと短い向き)
	float halfLength_ = 0.0f;
	float halfWidth_ = 0.0f;

	//着地の瞬間に重なっていたらダメージを受ける相手
	std::weak_ptr<Character> pLandTarget_;

	//着地のダメージ量
	int landDamage_ = 0;

	//モデル
	Model model_;

	//当たり判定
	CapsuleCollider* pCollider_ = nullptr;
};
