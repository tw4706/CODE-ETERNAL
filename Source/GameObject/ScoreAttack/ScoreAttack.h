#pragma once
#include "ScoreAttack/TimeLimit.h"
#include "ScoreAttack/Score.h"
#include "ScoreAttack/Result.h"
#include "ScoreAttack/EnemySpawner.h"
#include "Vector3.h"
#include <memory>
#include <optional>
#include <string>
#include <vector>

class Stage;
class EnemyBase;
class ItemBase;
class SaveData;
struct StageData;
struct StageInfo;
class ScoreAttack
{
public:
	/// <summary>
	/// 湧かせる敵の位置と種類
	/// </summary>
	struct SpawnRequest
	{
		Vector3 pos;
		std::string type;
	};

	void Init(const StageData& stageData, const StageInfo& stageInfo, const Stage& stage);

	/// <summary>
	/// 制限時間のあるステージかどうか
	/// </summary>
	bool IsEnabled() const { return isEnabled_; }

	/// <summary>
	/// リザルトを開いているかどうか
	/// </summary>
	bool IsResultOpen() const { return result_.IsOpen(); }

	/// <summary>
	/// 敵が湧くステージかどうか
	/// </summary>
	bool HasSpawner() const { return hasSpawner_; }

	/// <summary>
	/// 制限時間とスコアを進め、倒された敵のぶん時間を増やす
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	/// <param name="enemies">倒されたかを調べる敵</param>
	/// <param name="isStopTime">制限時間を止めるか</param>
	void Update(float deltaTime, const std::vector<std::shared_ptr<EnemyBase>>& enemies, bool isStopTime);

	/// <summary>
	/// 敵を湧かせるか決める
	/// </summary>
	/// <returns>湧かせる位置と種類。湧かせないフレームはnullopt</returns>
	std::optional<SpawnRequest> UpdateSpawn(float deltaTime, int enemyCount, const Vector3& playerPos);

	/// <summary>
	/// 倒した敵が落とすアイテムを確率で作る
	/// </summary>
	/// <returns>落とすアイテム。落とさないときはnullptr</returns>
	std::shared_ptr<ItemBase> CreateDropItem() const;

	/// <summary>
	/// 時間切れかどうか
	/// </summary>
	bool IsTimeUp() const;

	/// <summary>
	/// リザルトを開き、ハイスコアを保存する
	/// </summary>
	/// <param name="isTimeUp">時間切れで終わったか</param>
	/// <param name="saveData">ハイスコアを読み書きする</param>
	void OpenResult(bool isTimeUp, SaveData& saveData);

	/// <summary>
	/// リザルトの更新
	/// </summary>
	/// <returns>決定した項目。決定していなければNone</returns>
	Result::Choice UpdateResult(float deltaTime);

	/// <summary>
	/// 残り時間・スコア・リザルトを描く
	/// </summary>
	void Draw();

	//アイテムやデバッグ用のGUIに渡す
	TimeLimit& GetTimeLimit() { return timeLimit_; }
	Score& GetScore() { return score_; }
	EnemySpawner* GetSpawner() { return hasSpawner_ ? &spawner_ : nullptr; }

private:
	/// <summary>
	/// 倒され方に応じて増やす時間
	/// </summary>
	float KillTimeBonus(const EnemyBase& enemy) const;

	//制限時間のあるステージかどうか
	bool isEnabled_ = false;

	//敵が湧くステージかどうか
	bool hasSpawner_ = false;

	//湧かせた敵の数
	int spawnCount_ = 0;

	//倒し方ごとに増える時間
	float headShotTimeBonus_ = 0.0f;
	float kickTimeBonus_ = 0.0f;
	float knifeTimeBonus_ = 0.0f;
	float comboTimeBonus_ = 0.0f;

	//制限時間
	TimeLimit timeLimit_;

	//スコア
	Score score_;

	//リザルト
	Result result_;

	//敵の湧き
	EnemySpawner spawner_;
};
