#include "EnemyAttackManager.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"

namespace
{
	//全体の敵の攻撃クールタイム
	constexpr float kAllAttackCoolTime = 1.0f;

	//残しておく攻撃の記録の数
	constexpr size_t kLogMax = 8;
}

EnemyAttackManager::EnemyAttackManager()
{
}

EnemyAttackManager::~EnemyAttackManager()
{
}


void EnemyAttackManager::Init()
{
	attackCoolTime_ = 0.0f;
	elapsedTime_ = 0.0f;
	logs_.clear();

	//攻撃権の持ち主を空にする
	pAttackOwner_.reset();
}

void EnemyAttackManager::Update()
{
	//経過時間の取得
	const float deltaTime = GameTime::GetDeltaTime();

	elapsedTime_ += deltaTime;

	attackCoolTime_ -= deltaTime;

	if (attackCoolTime_ < 0.0f)
	{
		attackCoolTime_ = 0.0f;
	}
}

bool EnemyAttackManager::IsStartAttack(const std::string& attackerName, std::weak_ptr<EnemyBase> attackOwner)
{
	//攻撃の準備が完了しているかつ攻撃権の持ち主がいない場合
	if (IsReadyAttack() && pAttackOwner_.expired())
	{
		//誰がいつ攻撃を始めたかを残す
		AttackLog log;
		log.name = attackerName;
		log.time = elapsedTime_;
		if (!logs_.empty())
		{
			log.interval = elapsedTime_ - logs_.front().time;
		}
		logs_.push_front(log);
		if (logs_.size() > kLogMax)
		{
			logs_.pop_back();
		}

		//攻撃権の持ち主を代入
		pAttackOwner_ = attackOwner;

		return true;
	}

	return false;
}

float EnemyAttackManager::GetMaxCoolTime() const
{
	return kAllAttackCoolTime;
}

void EnemyAttackManager::ReleaseAttackOwner(EnemyBase* pAttackReleaseOwner)
{
	auto attackOwner = pAttackOwner_.lock();

	if (pAttackOwner_.expired())return;

	if (attackOwner.get() == pAttackReleaseOwner)
	{
		//全体のクールタイムを開始
		attackCoolTime_ = kAllAttackCoolTime;

		//攻撃権の持ち主を空にする
		pAttackOwner_.reset();
	}
}
