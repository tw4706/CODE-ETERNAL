#pragma once
#include "DropItem.h"

class HealthItem :public DropItem
{
public:
	/// <summary>
	/// 使うモデルのパス(先読み用)
	/// </summary>
	static const wchar_t* GetModelPath();

	HealthItem(int hp);
	virtual~HealthItem();

	virtual void Init()override;

protected:

	/// <summary>
	/// アイテムの効果
	/// </summary>
	virtual void ApplyEffect(Player& player) override;

private:

	//回復量
	int hp_ = 0;
};
