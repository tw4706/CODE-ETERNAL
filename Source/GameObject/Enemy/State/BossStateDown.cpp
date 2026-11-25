#include "BossStateDown.h"
#include "Enemy/EnemyBase.h"
#include "Enemy/Oppressor.h"
#include "GameTime.h"
#include "EffectManager.h"

namespace
{
	//ダウン時間
	constexpr float kDownTime = 4.0f;

	//星を出す頭からの高さ
	constexpr float kStunEffectHeight = 40.0f;
}

BossStateDown::BossStateDown(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void BossStateDown::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Down);

	//動きを停止
	pEnemy->StopMove();

	stunEffect_ = EffectManager::GetInstance().Play(EffectManager::EffectType::BossStun, pEnemy->GetHeadPos() + Vector3(0.0f, kStunEffectHeight, 0.0f));
}

void BossStateDown::Update()
{
	//ボスの関数を呼ぶのでOppressorに変換
	auto pEnemy = std::dynamic_pointer_cast<Oppressor>(pEnemy_.lock());
	if (!pEnemy) return;

	const float deltaTime = GameTime::GetDeltaTime();

	//星を頭に合わせる
	EffectManager::GetInstance().SetPos(stunEffect_, pEnemy->GetHeadPos() + Vector3(0.0f, kStunEffectHeight, 0.0f));

	//フィニッシュ攻撃のアプローチの際は何もしない
	if (pEnemy->IsFinishApproach())return;

	downTimer_ += deltaTime;

	//時間を数えて終了したら
	if (downTimer_ >= kDownTime)
	{
		//ダウンステートの終了を通知
		pEnemy->OnBossDownEnd();
	}
}

void BossStateDown::Exit()
{
	EffectManager::GetInstance().Stop(stunEffect_);
	stunEffect_ = -1;

	auto pEnemy = std::dynamic_pointer_cast<Oppressor>(pEnemy_.lock());
	if (!pEnemy) return;

	//一応終了を通知
	pEnemy->OnBossDownEnd();
}
