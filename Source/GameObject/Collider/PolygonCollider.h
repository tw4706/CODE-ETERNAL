#pragma once
#include "Component/Collider.h"

class PolygonCollider :public Collider
{
public:
	PolygonCollider(int modelHandle);
	virtual~PolygonCollider()override;

	void Update()override;

	/// <summary>
	/// コライダーのデバッグ描画
	/// </summary>
	/// <param name="color">描画する色</param>
	virtual void DebugDraw(unsigned int color)const override {};

	int GetModelHandle()const { return modelHandle_; }

private:
	int modelHandle_;	//モデルハンドル
};

