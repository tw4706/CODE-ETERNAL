#pragma once
#include <deque>
#include <string>
#include <memory>

class EnemyBase;
class EnemyAttackManager
{
public:
	/// <summary>
	/// 攻撃を始めた記録
	/// </summary>
	struct AttackLog
	{
		std::string name;		//攻撃を始めた敵の名前
		float time = 0.0f;		//攻撃を始めた時間
		float interval = -1.0f;	//前の攻撃からの間隔
	};

	EnemyAttackManager();
	~EnemyAttackManager();

	void Init();
	void Update();

	/// <summary>
	/// 攻撃していいかどうかを返す
	/// </summary>
	/// <returns>攻撃完了している場合はtrue,そうでない場合はfalseを返す</returns>
	bool IsReadyAttack()const { return attackCoolTime_ <= 0.0f; }

	/// <summary>
	/// 攻撃を開始するかどうか
	/// </summary>
	/// <param name="attackerName">攻撃する敵の名前</param>
	/// <param name="attackOwner">攻撃権の持ち主</param>
	/// <returns></returns>
	bool IsStartAttack(const std::string& attackerName,std::weak_ptr<EnemyBase>attackOwner);

	/// <summary>
	/// 全体のクールタイムの残り時間
	/// </summary>
	float GetCoolTime() const { return attackCoolTime_; }

	/// <summary>
	/// 全体のクールタイムの長さ
	/// </summary>
	float GetMaxCoolTime() const;

	/// <summary>
	/// 攻撃権を返す関数
	/// </summary>
	/// <returns></returns>
	void ReleaseAttackOwner(EnemyBase* pAttackReleaseOwner);

	/// <summary>
	/// 攻撃を始めた記録の取得
	/// </summary>
	const std::deque<AttackLog>& GetLogs() const { return logs_; }

	/// <summary>
	/// 今の攻撃権の持ち主の取得(デバッグ表示用)
	/// </summary>
	/// <returns>持ち主。いなければ空</returns>
	std::shared_ptr<EnemyBase> GetAttackOwner() const { return pAttackOwner_.lock(); }

private:
	//攻撃のクールタイム
	float attackCoolTime_ = 0.0f;

	//ステージ開始からの経過時間
	float elapsedTime_ = 0.0f;

	//今の攻撃権の持ち主
	std::weak_ptr<EnemyBase> pAttackOwner_;

	//攻撃を始めた記録
	std::deque<AttackLog> logs_;
};

