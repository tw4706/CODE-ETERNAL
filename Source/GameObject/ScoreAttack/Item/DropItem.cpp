#include "DropItem.h"
#include"GameTime.h"

namespace
{
    //Á‚¦‚é‚Ü‚Å‚ÌŠÔ
    constexpr float kLifeTime = 10.0f;
}

DropItem::DropItem()
{
}

DropItem::~DropItem()
{
}

void DropItem::Init()
{
    ItemBase::Init();

    lifeTimer_ = kLifeTime;
}

void DropItem::Update()
{
    ItemBase::Update();

    //c‚èŠÔ‚ğŒ¸‚ç‚·
    lifeTimer_ -= GameTime::GetDeltaTime();

    //ŠÔØ‚ê‚ÅÁ‚¦‚é
    if (lifeTimer_ <= 0.0f) Death();
}
