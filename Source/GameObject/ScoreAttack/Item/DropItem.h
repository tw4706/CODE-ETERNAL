#pragma once
#include "ItemBase.h"
class DropItem :public ItemBase
{
public:
	DropItem();
	~DropItem();

	virtual void Init()override;
	virtual void Update()override;

private:

	//アイテムが存在するタイマー
	float lifeTimer_ = 0.0f;
};

