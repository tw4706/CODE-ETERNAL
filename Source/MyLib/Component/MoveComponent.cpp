#include "MoveComponent.h"
#include "GameObject.h"
#include "GameTime.h"

namespace
{
	//重力
	constexpr float kVelocityY = 300.0f;
}

void MoveComponent::Update()
{
	float deltaTime = GameTime::GetDeltaTime();
	Vector3 pos = GetOwner()->GetPos();
	pos.x += velocity_.x * deltaTime;

	//Y軸の場合は重力を有効にするかつ接地していない場合に適用
	if (useGravity_ && !isGround_)
	{
		velocity_.y -= kVelocityY * deltaTime;
	}

	pos.y += velocity_.y * deltaTime;
	pos.z += velocity_.z * deltaTime;
	GetOwner()->SetPos(pos);
}

