#pragma once
#include "DropItem.h"

class BulletItem :public DropItem
{
public:
	/// <summary>
	/// 使うモデルのパス(先読み用)
	/// </summary>
	static const wchar_t* GetModelPath();

	BulletItem(int ammo);
	virtual~BulletItem();

	virtual void Init()override;

protected:

	/// <summary>
	/// アイテムの効果
	/// </summary>
	virtual void ApplyEffect(Player& player) override;

private:

	//増やす弾数
	int ammo_ = 0;
};
