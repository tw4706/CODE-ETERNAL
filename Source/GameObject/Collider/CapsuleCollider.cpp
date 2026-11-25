#include "CapsuleCollider.h"
#include "Collidable.h"
#include "Game.h"
#include "DebugRenderer.h"

CapsuleCollider::CapsuleCollider(float radius, float height, Vector3 centerPos):
	Collider(ColliderType::Capsule),
	radius_(radius),
	height_(height),
	useWorldPos_(false),
	centerOffset_(centerPos),
	worldA_({ 0.0f, 0.0f, 0.0f }),
	worldB_({ 0.0f, 0.0f, 0.0f })
{
}

CapsuleCollider::~CapsuleCollider()
{
}

void CapsuleCollider::Update()
{
	if (useWorldPos_) return;
	if (!pOwner_) return;

	//親オブジェクトのワールド座標を取得
	Vector3 ownerPos = pOwner_->GetPos();

	//カプセルの中心点を計算
	Vector3 center;
	center.x = ownerPos.x + centerOffset_.x;
	center.y = ownerPos.y + centerOffset_.y;
	center.z = ownerPos.z + centerOffset_.z;

	//カプセルの高さの半分を上下に振り分ける
	float halfHeight = height_ * Game::kHalf;

	//線分の向きに半分ずつ振り分ける
	worldA_ = center - axis_ * halfHeight;
	worldB_ = center + axis_ * halfHeight;
}

void CapsuleCollider::DebugDraw(unsigned int color) const
{
	DebugRenderer::GetInstance().Capsule(worldA_, worldB_, radius_, color, false, DebugCategory::Collider, kDebugDivNum);
}

void CapsuleCollider::SetWorldPos(const Vector3& worldA, const Vector3& worldB)
{
	worldA_ = worldA;
	worldB_ = worldB;
}

bool CapsuleCollider::SetUseWorldPos(bool useWPos)
{
	return useWorldPos_ = useWPos;
}
