#include "BulletItem.h"
#include"Player/Player.h"

namespace
{
	//ƒ‚ƒfƒ‹‚ÌƒpƒX‚ÆŠg‘å—¦
	const wchar_t* kModelPath = L"Data/MV1/AmmoBox.mv1";
	constexpr float kModelScale = 1.0f;
}

BulletItem::BulletItem(int ammo):
	ammo_(ammo)
{
}

BulletItem::~BulletItem()
{
}

void BulletItem::Init()
{
	DropItem::Init();

	LoadModel(kModelPath, kModelScale);
}

void BulletItem::ApplyEffect(Player& player)
{
	//—\”õ’e‚Ì’Ç‰Á
	player.AddReserveAmmo(ammo_);
}

const wchar_t* BulletItem::GetModelPath()
{
	return kModelPath;
}
