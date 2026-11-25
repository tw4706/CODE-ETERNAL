#pragma once
#include "Vector3.h"
#include <optional>
#include <random>
#include <string>
#include <vector>

/// <summary>
/// 経過時間ごとの湧き方
/// </summary>
struct SpawnPhase
{
	float startTime = 0.0f;		//この段階になる経過時間
	int maxEnemies = 0;			//同時にいる敵の数の上限
	float interval = 0.0f;		//上限を下回ってから補充するまでの時間
	float yariRate = 0.0f;		//湧く敵が突き型になる割合(0～1)
};

/// <summary>
/// 湧き方のCSVを読み込む
/// </summary>
/// <param name="path">CSVのパス(1行に1段階、経過時間の早い順)</param>
std::vector<SpawnPhase> LoadSpawnPhases(const std::wstring& path);

/// <summary>
/// スコアアタックの敵の湧き
/// 敵の数が上限を下回ったら、湧き地点(門)のどれかから1体ずつ補充する
/// 敵を作るのはゲームシーンで、ここでは「いつ・どこに」湧かせるかだけを決める
/// </summary>
class EnemySpawner
{
public:
	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="gatePositions">湧き地点(門)の位置</param>
	/// <param name="phases">経過時間ごとの湧き方</param>
	/// <param name="safeDistance">プレイヤーからこの距離より近い門からは湧かせない</param>
	void Init(const std::vector<Vector3>& gatePositions, const std::vector<SpawnPhase>& phases, float safeDistance);

	/// <summary>
	/// 更新
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	/// <param name="enemyCount">今いる敵の数</param>
	/// <param name="playerPos">プレイヤーの位置</param>
	/// <returns>このフレームに敵を湧かせる位置。湧かせないならnullopt</returns>
	std::optional<Vector3> Update(float deltaTime, int enemyCount, const Vector3& playerPos);

	/// <summary>
	/// 今の経過時間での湧き方
	/// 時間増加で延長した分は、最後の段階のまま続ける
	/// </summary>
	const SpawnPhase& GetCurrentPhase() const;

private:
	/// <summary>
	/// 湧かせる門を選ぶ
	/// </summary>
	/// <returns>選んだ門の番号。使える門がなければnullopt</returns>
	std::optional<int> ChooseGate(const Vector3& playerPos);

private:
	//湧き地点の位置
	std::vector<Vector3> gatePositions_;

	//経過時間ごとの湧き
	std::vector<SpawnPhase> phases_;

	//この距離より近い門からは湧かせない
	float safeDistance_ = 0.0f;

	//始まってからの経過時間
	float elapsedTime_ = 0.0f;

	//上限を下回ってからの時間
	float spawnTimer_ = 0.0f;

	//前回湧かせた門の番号と、同じ門が続いた回数
	int lastGate_ = -1;
	int sameGateCount_ = 0;

	//門をランダムに選ぶための乱数
	std::mt19937 random_{ std::random_device{}() };
};
