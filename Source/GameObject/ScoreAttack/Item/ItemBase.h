#pragma once
#include "Collidable.h"
#include"Model.h"

class Player;
class SphereCollider;
class ItemBase :public Collidable
{
public:
	ItemBase();
	virtual~ItemBase();

	virtual void Init()override;
	virtual void Update()override;
	virtual void Draw()override;

	/// <summary>
	/// 衝突判定
	/// </summary>
	/// <param name="other">当たった相手</param>
	/// <param name="myCollider">自身のコライダー</param>
	/// <param name="otherCollider">相手のコライダー</param>
	/// <param name="hitInfo">自身から見た衝突情報</param>
	virtual void OnCollision(Collidable& other, Collider& myCollider, Collider& otherCollider, const HitInfo& hitInfo) override;

protected:

	/// <summary>
	/// アイテムの効果
	/// </summary>
	virtual void ApplyEffect(Player& player) = 0;

	/// <summary>
	/// モデルの読み込み
	/// </summary>
	/// <param name="path">モデルのパス</param>
	/// <param name="scale">拡大率</param>
	void LoadModel(const wchar_t* path, float scale);

protected:

	//上下に揺らす用のタイマー
	float floatTimer_ = 0.0f;

	//取得したかどうか
	bool isObtained_ = false;

	//このフレームにプレイヤーと重なったか
	bool isTouching_ = false;  

	//表示するか
	bool isShowPrompt_ = false;

	//アイテムのモデル
	Model model_;

	//モデルの拡大率
	float modelScale_ = 1.0f;

	//仮の描画(球)の色。種類ごとに派生クラスのInitで変える
	unsigned int color_ = 0x00ff00;
};

