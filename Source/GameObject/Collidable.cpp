#include "Collidable.h"

Collidable::Collidable() {}
Collidable::~Collidable() {}

void Collidable::UpdateColliders()
{
	for (auto* pCollider : GetComponents<Collider>())
	{
		pCollider->Update();
	}
}

std::vector<Collider*> Collidable::GetColliders() const
{
	return GetComponents<Collider>();
}
