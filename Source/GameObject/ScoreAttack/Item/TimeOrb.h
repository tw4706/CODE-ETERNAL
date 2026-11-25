#pragma once
#include "ItemBase.h"

class TimeLimit;
class TimeOrb :public ItemBase
{
public:
	/// <summary>
	/// 使うモデルのパス(先読み用)
	/// </summary>
	static const wchar_t* GetModelPath();

	TimeOrb(float time, TimeLimit& timeLimit);
	virtual~TimeOrb();

	virtual void Init()override;

protected:

	/// <summary>
	/// アイテムの効果
	/// </summary>
	virtual void ApplyEffect(Player& player) override;

private:

	//増やす時間
	float time_ = 0.0f;

	//制限時間
	TimeLimit& timeLimit_;
};

