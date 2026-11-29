#include "BossStateDown.h"
#include "Enemy/EnemyBase.h"
#include "Enemy/Oppressor.h"
#include "GameTime.h"
#include "EffectManager.h"
#include "SoundManager.h"
#include <DxLib.h>

namespace
{
	//ダウン時間
	constexpr float kDownTime = 4.0f;

	//ダウン中に傷から血を噴き出す間隔
	constexpr float kDownBloodInterval = 0.7f;

	//血の向きをばらつかせる
	constexpr int kRandomYawDiv = 360;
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

	//巨体が倒れ込んだ土煙
	EffectManager::GetInstance().Play(EffectManager::EffectType::BossLandDust, pEnemy->GetPos());
	SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::BossDown, pEnemy->GetPos());

	//倒れた直後から傷の血を噴き出す
	bloodTimer_ = 0.0f;
}

void BossStateDown::Update()
{
	//ボスの関数を呼ぶのでOppressorに変換
	auto pEnemy = std::dynamic_pointer_cast<Oppressor>(pEnemy_.lock());
	if (!pEnemy) return;

	const float deltaTime = GameTime::GetDeltaTime();

	//ダウン中は、一定の間隔で首の傷から血を噴き出す
	bloodTimer_ -= deltaTime;
	if (bloodTimer_ <= 0.0f)
	{
		const float randomYaw = static_cast<float>(GetRand(kRandomYawDiv)) / kRandomYawDiv * DX_TWO_PI_F;
		EffectManager::GetInstance().Play(EffectManager::EffectType::BossDownBlood, pEnemy->GetNeckPos(), Vector3(0.0f, randomYaw, 0.0f));
		bloodTimer_ = kDownBloodInterval;
	}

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
	auto pEnemy = std::dynamic_pointer_cast<Oppressor>(pEnemy_.lock());
	if (!pEnemy) return;

	//ダウン終了
	pEnemy->OnBossDownEnd();
}
