#pragma once
#include <memory>
#include <vector>

class EnemyBase;
class Player;

/// <summary>
/// 初めて突きを受けるときに時間をほぼ止めて、パリィを押させる
/// </summary>
class ParryTutorial
{
public:
	/// <summary>
	/// このステージで使うかどうか
	/// </summary>
	void SetEnabled(bool isEnabled) { isEnabled_ = isEnabled; }

	/// <summary>
	/// 突きを見つけてスローを始め、押されたら戻す
	/// </summary>
	/// <param name="enemies">敵</param>
	/// <param name="player">プレイヤー</param>
	/// <param name="realDeltaTime">スローに関係ない経過時間</param>
	void Update(const std::vector<std::shared_ptr<EnemyBase>>& enemies, const Player& player, float realDeltaTime);

	/// <summary>
	/// スローを始めたフレームか
	/// </summary>
	bool IsStarted() const { return isStarted_; }

	/// <summary>
	/// スローを終えたフレームか
	/// </summary>
	bool IsEnded() const { return isEnded_; }

	/// <summary>
	/// 画面の演出の強さ(0から1)
	/// </summary>
	float GetEffectRate() const { return effectRate_; }

private:
	/// <summary>
	/// スローを終える
	/// </summary>
	void End();

	bool isEnabled_ = false;

	//スロー中か
	bool isActive_ = false;

	//このフレームで始めた・終えたか
	bool isStarted_ = false;
	bool isEnded_ = false;

	//スローにした回数
	int tryCount_ = 0;

	//スローにしてからの時間(実時間)
	float timer_ = 0.0f;

	//画面の演出の強さ
	float effectRate_ = 0.0f;

	//突いてきている敵
	std::weak_ptr<EnemyBase> pTarget_;

	//突いている敵
	std::vector<std::weak_ptr<EnemyBase>> thrusting_;
};
