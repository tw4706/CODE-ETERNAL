#include "HealthItem.h"
#include"Player/Player.h"

namespace
{
	//ƒ‚ƒfƒ‹‚ÌƒpƒX‚ÆŠg‘å—¦
	const wchar_t* kModelPath = L"Data/MV1/Heart.mv1";
	constexpr float kModelScale = 0.5f;
}

HealthItem::HealthItem(int hp):
	hp_(hp)
{
}

HealthItem::~HealthItem()
{
}

void HealthItem::Init()
{
	DropItem::Init();

	LoadModel(kModelPath, kModelScale);
}

void HealthItem::ApplyEffect(Player& player)
{
	//‘Ì—Í‚Ì‰ñ•œ
	player.Heal(hp_);
}

const wchar_t* HealthItem::GetModelPath()
{
	return kModelPath;
}
