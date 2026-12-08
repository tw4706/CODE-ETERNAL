#pragma once
#include <memory>
#include <vector>

class EnemyBase;
class Player;

/// <summary>
/// 初めて敵が迫ったときと初めて蹴れるときに時間をほぼ止めて、構え・射撃・蹴りを教える
/// </summary>
class FightTutorial
{
public:
	/// <summary>
	/// 教えている段階
	/// </summary>
	enum class Step
	{
		None,
		Aim,		//構える
		Shoot,		//頭を撃つ
		Kick,		//蹴る
	};

	/// <summary>
	/// このステージで使うかどうか
	/// </summary>
	void SetEnabled(bool isEnabled) { isEnabled_ = isEnabled; }

	/// <summary>
	/// きっかけを見つけて段階を進める
	/// </summary>
	/// <param name="enemies">敵</param>
	/// <param name="player">プレイヤー</param>
	/// <param name="realDeltaTime">スローに関係ない経過時間</param>
	void Update(const std::vector<std::shared_ptr<EnemyBase>>& enemies, const Player& player, float realDeltaTime);

	/// <summary>
	/// このフレームで始めた段階(無ければNone)
	/// </summary>
	Step GetStartedStep() const { return startedStep_; }

	/// <summary>
	/// このフレームで教え終えたか
	/// </summary>
	bool IsEnded() const { return isEnded_; }

	/// <summary>
	/// 画面の演出の強さ(0から1)
	/// </summary>
	float GetEffectRate() const { return effectRate_; }

private:
	/// <summary>
	/// 段階を始める
	/// </summary>
	void Begin(Step step);

	/// <summary>
	/// 教え終える
	/// </summary>
	void End();

	/// <summary>
	/// 気づいた敵が近くにいるか
	/// </summary>
	bool IsEnemyComing(const std::vector<std::shared_ptr<EnemyBase>>& enemies, const Player& player) const;

	bool isEnabled_ = false;

	//今の段階
	Step step_ = Step::None;

	//このフレームで始めた・終えたか
	Step startedStep_ = Step::None;
	bool isEnded_ = false;

	//教え終えたか
	bool isAimDone_ = false;
	bool isKickDone_ = false;

	//段階を始めてからの時間(実時間)
	float timer_ = 0.0f;

	//画面の演出の強さ
	float effectRate_ = 0.0f;
};
