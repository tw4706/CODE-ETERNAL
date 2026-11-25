#include "ScoreAttack.h"
#include "Stage/Stage.h"
#include "Stage/StageData.h"
#include "Enemy/EnemyBase.h"
#include "ScoreAttack/Item/ItemBase.h"
#include "ScoreAttack/Item/BulletItem.h"
#include "ScoreAttack/Item/HealthItem.h"
#include "SaveData.h"
#include "EffectManager.h"
#include <cassert>
#include <Dxlib.h>

namespace
{
	//湧き地点(門)の目印のフレーム名
	const wchar_t* const kSpawnMarkerNames[] =
	{
		L"Spawn_Marker_N",
		L"Spawn_Marker_S",
		L"Spawn_Marker_W",
		L"Spawn_Marker_E",
	};

	//湧かせる敵の種類
	const std::string kSpawnNormalType = "TZombie";
	const std::string kSpawnYariType = "YariZombie";


	//倒した敵がアイテムを落とす確率
	constexpr int kBulletDropRate = 40;
	constexpr int kHealthDropRate = 20;

	//弾アイテムで増える予備弾数
	constexpr int kBulletItemAmmo = 10;

	//回復アイテムの回復量
	constexpr int kHealthItemHp = 20;
}

void ScoreAttack::Init(const StageData& stageData, const StageInfo& stageInfo, const Stage& stage)
{
	//敵の湧き
	hasSpawner_ = !stageInfo.spawnPath.empty();
	if (hasSpawner_)
	{
		//湧き地点の目印の位置を集める
		std::vector<Vector3> gatePositions;
		for (const wchar_t* markerName : kSpawnMarkerNames)
		{
			std::optional<Vector3> pos = stage.FindMarkerPos(markerName);
			assert(pos && "ステージに湧き地点の目印がありません");
			if (pos) gatePositions.push_back(*pos);
		}

		const float safeDistance = stageData.spawnSafeCells * stage.GetCellSize();
		spawner_.Init(gatePositions, LoadSpawnPhases(stageInfo.spawnPath), safeDistance);
	}

	//制限時間
	isEnabled_ = stageData.timeLimit > 0.0f;

	//有効なら
	if (IsEnabled())
	{
		timeLimit_.Init(stageData.timeLimit);
		score_.Init();
		result_.Init({ stageData.rankS, stageData.rankA, stageData.rankB });

		headShotTimeBonus_ = stageData.headShotTimeBonus;
		kickTimeBonus_ = stageData.kickTimeBonus;
		knifeTimeBonus_ = stageData.knifeTimeBonus;
		comboTimeBonus_ = stageData.comboTimeBonus;
	}
}

void ScoreAttack::Update(float deltaTime, const std::vector<std::shared_ptr<EnemyBase>>& enemies, bool isStopTime)
{
	//有効でない場合は何もしない
	if (!IsEnabled())return;

	//制限時間の更新
	if (!isStopTime)
	{
		timeLimit_.Update(deltaTime);
	}

	//スコアの更新
	score_.Update(deltaTime);

	for (auto& pEnemy : enemies)
	{
		//倒したときの時間ボーナス処理
		if (pEnemy->CountKill())
		{
			float bonus = KillTimeBonus(*pEnemy);
			if (score_.AddKill(100))
			{
				bonus += comboTimeBonus_;
			}
			if (bonus > 0.0f) timeLimit_.AddTime(bonus);
		}
	}
}

std::optional<ScoreAttack::SpawnRequest> ScoreAttack::UpdateSpawn(float deltaTime, int enemyCount, const Vector3& playerPos)
{
	std::optional<Vector3> spawnPos = spawner_.Update(deltaTime, static_cast<int>(enemyCount),playerPos);
	if (!spawnPos) return std::nullopt;

	EffectManager::GetInstance().Play(EffectManager::EffectType::EnemySpawn, *spawnPos);

	//今の段階の割合で突き型にする
	const float yariRate = spawner_.GetCurrentPhase().yariRate;
	const bool isYari = GetRand(99) < static_cast<int>(yariRate * 100.0f);
	
	//生成のリクエスト
	//敵の生成を槍の敵かどうかを判断する
	ScoreAttack::SpawnRequest spawnRequest = { *spawnPos,isYari ? kSpawnYariType : kSpawnNormalType };

	return spawnRequest;
}

std::shared_ptr<ItemBase> ScoreAttack::CreateDropItem() const
{
	//アイテムはスコアアタックだけ
	if (!isEnabled_) return nullptr;

	//0から99で落とすアイテムを決める
	const int rand = GetRand(99);

	if (rand < kBulletDropRate)
	{
		return std::make_shared<BulletItem>(kBulletItemAmmo);
	}
	else if (rand < kBulletDropRate + kHealthDropRate)
	{
		return std::make_shared<HealthItem>(kHealthItemHp);
	}

	return nullptr;
}

bool ScoreAttack::IsTimeUp() const
{
	return timeLimit_.IsTimeUp();
}

void ScoreAttack::OpenResult(bool isTimeUp, SaveData& saveData)
{
	//スコアの取得
	const int score = score_.GetScore();

	//リザルトを表示
	result_.Open(isTimeUp, score_.GetScore(), score_.GetKillCount(), score_.GetMaxCombo(), saveData.GetHighScore());

	//ハイスコアの更新
	saveData.UpdateHighScore(score);

	//セーブデータに保存
	saveData.Save();
}

Result::Choice ScoreAttack::UpdateResult(float deltaTime)
{
	const Result::Choice choice = result_.Update(deltaTime);
	if (choice == Result::Choice::None) return Result::Choice::None;

	//選択肢によってスコアアタックのメニューの返す先を変更する
	if (choice == Result::Choice::Retry)
	{
		return Result::Choice::Retry;
	}
	else
	{
		return Result::Choice::StageSelect;
	}
}

void ScoreAttack::Draw() const
{
	//制限時間のあるステージだけ残り時間を出す
	if (isEnabled_)
	{
		timeLimit_.Draw();

		score_.Draw();

		//リザルト
		result_.Draw();
	}
}

float ScoreAttack::KillTimeBonus(const EnemyBase& enemy) const
{
	switch (enemy.GetKillType())
	{
	case EnemyBase::HitType::HeadShot: return headShotTimeBonus_;
	case EnemyBase::HitType::Kick: return kickTimeBonus_;
	case EnemyBase::HitType::Knife: return knifeTimeBonus_;
	default: return 0.0f;
	}
}
