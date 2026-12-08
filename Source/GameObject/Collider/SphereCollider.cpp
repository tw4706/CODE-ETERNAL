#include "SphereCollider.h"
#include "GameObject.h"
#include "DebugRenderer.h"

SphereCollider::SphereCollider(float radius, const Vector3& centerOffset):
	Collider(ColliderType::Sphere),
	radius_(radius),
	useWorldPos_(false),
	centerOffset_(centerOffset)
{
}

SphereCollider::~SphereCollider()
{
}

void SphereCollider::Update()
{
	if (useWorldPos_) return;
	if (!pOwner_) return;

	//持ち主の座標にオフセットを加えて中心座標とする
	pos_ = pOwner_->GetPos() + centerOffset_;
}

void SphereCollider::DebugDraw(unsigned int color) const
{
	DebugRenderer::GetInstance().Sphere(pos_, radius_, color, false, DebugCategory::Collider, kDebugDivNum);
}
