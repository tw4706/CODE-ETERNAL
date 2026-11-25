#pragma once
#include "EnemyBase.h"
class TZombie :public EnemyBase
{
public:
	/// <summary>
	/// 使うモデルのパス(先読み用)
	/// </summary>
	static const wchar_t* GetModelPath();

	TZombie();
	virtual ~TZombie();

	void Init() override;

	/// <summary>
	/// 噛みつけるかどうか
	/// Tゾンビの場合だけ噛みつきたいからtrueにする
	/// </summary>
	/// <returns></returns>
	virtual bool IsGrab()const override { return true; }
};

