#pragma once
#include "Collidable.h"
#include "Model.h"
#include <string>

class PolygonCollider;
/// <summary>
/// ステルスステージに配置するためのがれきのクラス
/// </summary>
class Rubble :public Collidable
{
public:
	Rubble();
	~Rubble() override;

	/// <summary>
	/// モデルを読み込んで当たり判定を作る
	/// </summary>
	void Init() override;
	void Update() override;
	void Draw() override;

	/// <summary>
	/// 衝突判定
	/// </summary>
	/// <param name="myCollider">自身のコライダー</param>
	/// <param name="otherCollider">相手のコライダー</param>
	/// <param name="hitInfo">自身から見た衝突情報</param>
	virtual void OnCollision(Collidable& other, Collider& myCollider, Collider& otherCollider, const HitInfo& hitInfo) override;

	/// <summary>
	/// モデルのパスを設定する
	/// </summary>
	/// <param name="collisionModelPath">当たり判定用のモデルのパス</param>
	/// <param name="drawModelPath">描画用のモデルのパス</param>
	void SetModelPaths(const std::wstring& collisionModelPath, const std::wstring& drawModelPath);

	/// <summary>
	/// トリガーが作動しているかどうかを返す
	/// </summary>
	/// <returns></returns>
	bool IsTriggered() const { return isTriggered_; }

	/// <summary>
	/// がれきを生成する関数
	/// </summary>
	void CreateRubble();

private:

	//トリガーが作動しているかどうか
	bool isTriggered_ = false;

	//表示するかどうか
	bool isVisible_ = false;

	//当たり判定用のモデル
	Model collisionModel_;

	//描画用のモデル
	Model drawModel_;

	//当たり判定用のコライダー
	PolygonCollider* pCollider_ = nullptr;

	//当たり判定用のモデルのパス
	std::wstring collisionModelPath_;

	//描画用のモデルのパス
	std::wstring drawModelPath_;
};
