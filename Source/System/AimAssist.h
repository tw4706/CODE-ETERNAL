#pragma once
#include<vector>
#include<memory>

class Player;
class Physics;
class EnemyBase;
class PlayerCamera;
class AimAssist
{
public:
	AimAssist();
	~AimAssist();

	/// <summary>
	/// 更新
	/// </summary>
	/// <param name="player">プレイヤー</param>
	/// <param name="camera">プレイヤーカメラ</param>
	/// <param name="enemies">敵</param>
	/// <param name="physics">物理挙動</param>
	/// <param name="strength">強さ</param>
	void Update(const Player& player, const PlayerCamera& camera,
		const std::vector<std::shared_ptr<EnemyBase>>& enemies,
		const Physics& physics, float strength);

	/// <summary>
	/// 拡大率の取得
	/// </summary>
	/// <returns></returns>
	float GetRateScale()const { return rateScale_; }

	/// <summary>
	/// 加える角度の取得
	/// </summary>
	/// <returns></returns>
	float GetYawAdd()const { return yawAdd_; }
	float GetPitchAdd()const { return pitchAdd_; }

private:

	float rateScale_ = 1.0f;
	float yawAdd_ = 0.0f;
	float pitchAdd_ = 0.0f;

	//ターゲットとなる敵
	std::weak_ptr<EnemyBase> pTarget_;
};

