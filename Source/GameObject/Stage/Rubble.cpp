#include "Rubble.h"
#include "Collider/PolygonCollider.h"
#include "Matrix4x4.h"
#include <DxLib.h>
#include <cassert>

namespace
{
	//当たり判定用の分割数
	constexpr int kCollDivNum = 2;
}

Rubble::Rubble()
{
}

Rubble::~Rubble()
{
}

void Rubble::Init()
{

	//モデルの読み込み
	collisionModel_.Load(collisionModelPath_.c_str());
	drawModel_.Load(drawModelPath_.c_str());

	//当たり判定の作成
	collisionModel_.SetMatrix(GetWorldMatrix());
	MV1SetupCollInfo(collisionModel_.GetHandle(), -1, kCollDivNum, kCollDivNum, kCollDivNum);

	//当たり判定の設定
	SetSide(Side::Neutral);
	SetIsStatic(true);
	//当たり判定のトリガー、レイキャストの対象かどうかの設定
	auto collider = std::make_unique<PolygonCollider>(collisionModel_.GetHandle());
	collider->SetIsTrigger(true);
	collider->SetIsRaycastTarget(false);

	//コライダーのポインタを保存
	pCollider_ = collider.get();

	//コライダーコンポーネントの追加
	AddComponent(std::move(collider));
}

void Rubble::Update()
{
}

void Rubble::Draw()
{
	//描画用のモデルだけを描画する
	drawModel_.SetMatrix(GetWorldMatrix());

	//表示するフラグが立っている場合のみ描画
	if (isVisible_)
	{
		drawModel_.Draw();
	}
}

void Rubble::OnCollision(Collidable& other, Collider& myCollider, Collider& otherCollider, const HitInfo& hitInfo)
{
	//衝突した相手がプレイヤーではない場合は何もしない
	if (other.GetSide() != Side::Player)return;

	//プレイヤーと衝突している場合はトリガーが作動しているフラグを立てる
	isTriggered_ = true;
}

void Rubble::SetModelPaths(const std::wstring& collisionModelPath, const std::wstring& drawModelPath)
{
	collisionModelPath_ = collisionModelPath;
	drawModelPath_ = drawModelPath;
}

void Rubble::CreateRubble()
{
	assert(pCollider_ != nullptr && "コライダーが作成されていません。Init()を呼んでください。");

	pCollider_->SetIsTrigger(false);
	pCollider_->SetIsRaycastTarget(true);
	isVisible_ = true;
}
