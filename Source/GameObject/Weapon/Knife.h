#pragma once
#include "Weapon.h"
class Knife :public Weapon
{
public:
	/// <summary>
	/// 使うモデルのパス(先読み用)
	/// </summary>
	static const wchar_t* GetModelPath();

	Knife();
	virtual~Knife();

	virtual void Init()override;
	virtual void Update()override;
	virtual void Draw()override;

	/// <summary>
	/// 指定した位置で血のエフェクトを再生する
	/// </summary>
	/// <param name="pos">再生するワールド座標</param>
	/// <param name="rot">回転(ラジアン)</param>
	void PlayBloodEffect(const Vector3& pos, const Vector3& rot);
};

