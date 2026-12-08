#pragma once
#include "ComponentBase.h"
#include "Vector3.h"

class MoveComponent :public ComponentBase
{
public:
	//重力
	static constexpr float kGravity = 300.0f;

	void Init() override {}
	void Update() override;

	/// <summary>
	/// 移動速度の設定
	/// </summary>
	/// <param name="velocity">移動量</param>
	void SetVelocity(const Vector3& velocity) { velocity_ = velocity; }

	/// <summary>
	/// 現在の移動速度の取得
	/// </summary>
	const Vector3& GetVelocity() const { return velocity_; }

	/// <summary>
	/// 重力を使用するかどうか
	/// </summary>
	bool UseGravity()const { return useGravity_; }

	/// <summary>
	/// 重力の使用を設定
	/// </summary>
	/// <param name="use">重力を使用するかどうか</param>
	void SetUseGravity(bool use) { useGravity_ = use; }

	/// <summary>
	/// 地面に設置しているかどうかの設定
	/// </summary>
	/// <param name="isGround">地面に設置しているかどうか</param>
	void SetGrounded(bool isGround) { isGround_ = isGround; }

	/// <summary>
	/// 接地しているかどうか
	/// </summary>
	bool IsGrounded()const { return isGround_; }

private:
	//移動量
	Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };

	//重力を受けるかどうか
	bool useGravity_ = false;

	//接地しているかどうか
	bool isGround_ = false;
};

