#pragma once

class Stage;
class Vector3;
struct BossIntroData;
class BossIntroTrigger
{
public:
	void Init(const BossIntroData& data, const Stage& stage, bool isEnabled);

	/// <summary>
	/// プレイヤーが線を越えたか調べる
	/// </summary>
	/// <param name="playerPos">プレイヤーの位置</param>
	void Update(const Vector3& playerPos);

	/// <summary>
	/// このフレームで線を越えたか
	/// </summary>
	bool IsTriggered() const { return isTriggered_; }

	/// <summary>
	/// 登場演出のあるステージかどうか
	/// </summary>
	bool IsEnabled() const { return isEnabled_; }

private:
	//登場演出のあるステージかどうか
	bool isEnabled_ = false;

	//もう始めたかどうか
	bool isStarted_ = false;

	//このフレームで線を越えたか
	bool isTriggered_ = false;

	//線のZ座標
	float triggerZ_ = 0.0f;

	//ボスの着地点のZ座標
	float landZ_ = 0.0f;
};
