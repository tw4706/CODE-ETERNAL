#include "EnemySpawner.h"
#include "CSV.h"
#include <cassert>

namespace
{
	//同じ門から続けて湧かせてよい回数(3回続かないようにする)
	constexpr int kMaxSameGateInRow = 2;
}

std::vector<SpawnPhase> LoadSpawnPhases(const std::wstring& path)
{
	const CSV::Table csv = CSV::Read(path);

	std::vector<SpawnPhase> phases;
	if (csv.empty()) return phases;

	//列名から列番号を一度だけ調べておく
	const int startTimeCol = CSV::FindColumn(csv, "StartTime");
	const int maxEnemiesCol = CSV::FindColumn(csv, "MaxEnemies");
	const int intervalCol = CSV::FindColumn(csv, "Interval");
	assert(startTimeCol != -1 && maxEnemiesCol != -1 && intervalCol != -1 && "湧き方のCSVに列がありません");

	//突き型の割合は書いていなければ0(通常型のみ)
	const int yariRateCol = CSV::FindColumn(csv, "YariRate");

	//2行目からが1段階ずつのデータ
	for (size_t i = 1; i < csv.size(); ++i)
	{
		const CSV::Row& row = csv[i];

		SpawnPhase phase;
		phase.startTime = CSV::ToFloat(CSV::GetCell(row, startTimeCol));
		phase.maxEnemies = static_cast<int>(CSV::ToFloat(CSV::GetCell(row, maxEnemiesCol)));
		phase.interval = CSV::ToFloat(CSV::GetCell(row, intervalCol));

		const std::string& yariRate = CSV::GetCell(row, yariRateCol);
		if (!yariRate.empty()) phase.yariRate = CSV::ToFloat(yariRate);

		phases.push_back(phase);
	}

	return phases;
}

void EnemySpawner::Init(const std::vector<Vector3>& gatePositions, const std::vector<SpawnPhase>& phases, float safeDistance)
{
	assert(!gatePositions.empty() && "湧き地点がありません");
	assert(!phases.empty() && "湧き方がありません");

	gatePositions_ = gatePositions;
	phases_ = phases;
	safeDistance_ = safeDistance;

	elapsedTime_ = 0.0f;
	spawnTimer_ = 0.0f;
	lastGate_ = -1;
	sameGateCount_ = 0;
}

std::optional<Vector3> EnemySpawner::Update(float deltaTime, int enemyCount, const Vector3& playerPos)
{
	if (gatePositions_.empty() || phases_.empty()) return std::nullopt;

	elapsedTime_ += deltaTime;

	const SpawnPhase& phase = GetCurrentPhase();

	//上限に達している間は補充しない(下回ったときから数え直す)
	if (enemyCount >= phase.maxEnemies)
	{
		spawnTimer_ = 0.0f;
		return std::nullopt;
	}

	spawnTimer_ += deltaTime;
	if (spawnTimer_ < phase.interval) return std::nullopt;

	//使える門がなければ、タイマーはそのままで次のフレームにもう一度試す
	std::optional<int> gate = ChooseGate(playerPos);
	if (!gate) return std::nullopt;

	spawnTimer_ = 0.0f;
	return gatePositions_[*gate];
}

const SpawnPhase& EnemySpawner::GetCurrentPhase() const
{
	//経過時間を過ぎている段階のうち、一番後のもの
	const SpawnPhase* pCurrent = &phases_.front();
	for (const auto& phase : phases_)
	{
		if (elapsedTime_ >= phase.startTime)
		{
			pCurrent = &phase;
		}
	}
	return *pCurrent;
}

std::optional<int> EnemySpawner::ChooseGate(const Vector3& playerPos)
{
	//プレイヤーから離れている門を集める
	std::vector<int> candidates;
	for (int i = 0; i < static_cast<int>(gatePositions_.size()); ++i)
	{
		Vector3 toPlayer = playerPos - gatePositions_[i];
		toPlayer.y = 0.0f;
		if (toPlayer.LengthSq() < safeDistance_ * safeDistance_) continue;

		candidates.push_back(i);
	}
	if (candidates.empty()) return std::nullopt;

	//同じ門が続きすぎていたら、他に使える門があるときだけ外す
	if (sameGateCount_ >= kMaxSameGateInRow && candidates.size() >= 2)
	{
		std::erase(candidates, lastGate_);
	}

	std::uniform_int_distribution<int> dist(0, static_cast<int>(candidates.size()) - 1);
	const int gate = candidates[dist(random_)];

	//同じ門が続いた回数を数える
	sameGateCount_ = (gate == lastGate_) ? sameGateCount_ + 1 : 1;
	lastGate_ = gate;

	return gate;
}
