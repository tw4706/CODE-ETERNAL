#include "ItemBase.h"
#include"Player/Player.h"
#include"Input.h"
#include"GameTime.h"
#include"Collider/SphereCollider.h"
#include"EffectManager.h"
#include"SoundManager.h"
#include<memory>

namespace
{
	//当たり判定の半径
	constexpr float kColliderRadius = 60.0f;

	//表示する高さ
	constexpr float kPromptHeight = 100.0f;

	//上下に動く幅
	constexpr float kFloatHeight = 7.0f;

	//上下に動く速さ
	constexpr float kFloatSpeed = 3.0f;
}

ItemBase::ItemBase()
{
}

ItemBase::~ItemBase()
{
}

void ItemBase::Init()
{
	//当たり判定の設定
	SetSide(Side::Neutral);

	//当たり判定のトリガー、レイキャストの対象かどうかの設定
	auto collider= std::make_unique<SphereCollider>(kColliderRadius);
	collider->SetIsTrigger(true);
	collider->SetIsRaycastTarget(false);

	//コライダーコンポーネントの追加
	//これはコライダーをアイテムのコンポーネントのリストに渡している
	AddComponent(std::move(collider));
}

void ItemBase::Update()
{
	//時間を更新
	floatTimer_ += GameTime::GetDeltaTime();

	//ボタン表示フラグを立てる
	isShowPrompt_ = isTouching_;
	isTouching_ = false;
}

void ItemBase::Draw()
{
	if (model_.GetHandle() != -1)
	{
		//上下の揺れ
		float offsetY = sinf(floatTimer_ * kFloatSpeed) * kFloatHeight;

		//モデルの描画
		model_.SetMatrix(Matrix4x4::Scale(modelScale_, modelScale_, modelScale_) *
			GetWorldMatrix() *
			Matrix4x4::Translate(0.0f, offsetY, 0.0f));

		model_.Draw();
	}
	else
	{
		//モデルがない場合球を描画
		DrawSphere3D(pos_.ToDxlibVector(), kColliderRadius, 8, color_, color_, true);
	}

	if (isShowPrompt_)
	{
		//画面の座標に変換
		VECTOR screenPos = ConvWorldPosToScreenPos((pos_ + Vector3(0.0f, kPromptHeight, 0.0f)).ToDxlibVector());
		DrawString(static_cast<int>(screenPos.x), static_cast<int>(screenPos.y), L"P / B：拾う", 0xffffff);
	}
}

void ItemBase::LoadModel(const wchar_t* path, float scale)
{
	model_.Load(path);
	modelScale_ = scale;
}

void ItemBase::OnCollision(Collidable& other, Collider& myCollider, Collider& otherCollider, const HitInfo& hitInfo)
{
	//衝突した相手がプレイヤーではない場合は何もしない
	if (other.GetSide() != Side::Player)return;

	//プレイヤーと重なっている
	isTouching_ = true;

	//拾うボタンを押していなければ取らない
	if (!Input::GetInstance().IsTriggered("pickup")) return;

	//取得している場合は何もしない
	if (isObtained_)return;

	//コライダブルからプレイヤーへの変換
	auto* player = dynamic_cast<Player*>(&other);
	if (!player) return;

	//効果フラグを立てる
	isObtained_ = true;

	//効果を適用
	ApplyEffect(*player);

	//拾ったときの光るエフェクトを出す
	EffectManager::GetInstance().Play(EffectManager::EffectType::ItemPickup, pos_);
	SoundManager::GetInstance().PlaySe(SoundManager::SeType::ItemGet);

	//オブジェクトの消滅
	Death();
}
