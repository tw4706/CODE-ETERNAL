#pragma once
#include "Component/Collider.h"
#include"Vector3.h"

class SphereCollider :public Collider
{
public:
	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="radius">半径</param>
	/// <param name="centerOffset">持ち主の座標からのオフセット</param>
	SphereCollider(float radius, const Vector3& centerOffset = { 0.0f,0.0f,0.0f });
	virtual~SphereCollider()override;

	void Update()override;

	/// <summary>
	/// コライダーのデバッグ描画
	/// </summary>
	/// <param name="color">描画する色</param>
	virtual void DebugDraw(unsigned int color)const override;

	float GetRadius()const { return radius_; }

	const Vector3& GetPos()const { return pos_; }

	void SetPos(const Vector3& pos) { pos_ = pos; }

	/// <summary>
	/// ワールド座標を直接指定するかどうか
	/// </summary>
	/// <param name="useWPos">trueならSetPosの座標を使い、持ち主に追従しない</param>
	void SetUseWorldPos(bool useWPos) { useWorldPos_ = useWPos; }
private:
	Vector3 pos_;
	float radius_;			//半径
	bool useWorldPos_;
	Vector3 centerOffset_;	//持ち主の座標からのオフセット
};

