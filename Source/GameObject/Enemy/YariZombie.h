#pragma once
#include "EnemyBase.h"

class YariZombie :public EnemyBase
{
public:
	/// <summary>
	/// 使うモデルのパス(先読み用)
	/// </summary>
	static const wchar_t* GetModelPath();

	YariZombie();
	virtual~YariZombie();

	void Init()override;

	/// <summary>
	/// パリィされたら怯んで、蹴りの相手になる
	/// </summary>
	void OnParried()override;

protected:

	/// <summary>
	/// 攻撃のステートに切り替える
	/// </summary>
	virtual void ChangeToAttackState()override;
};

