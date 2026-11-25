#include "EnemyStateDeath.h"
#include "Enemy/EnemyBase.h"
#include "EffectManager.h"
#include "GameTime.h"
#include <algorithm>

namespace
{
	//•‚­‚È‚èØ‚é‚Ü‚Å‚ÌŠÔ
	constexpr float kDarkenTime = 0.6f;

	//ƒUƒR‚ª“|‚ê‚Ä‚©‚ç—n‚¯Ø‚é‚Ü‚Å‚ÌŠÔ
	constexpr float kMeltTime = 2.4f;

	//—n‚¯Ø‚é‚Ü‚Å‚É°‚Ö’¾‚Ş[‚³
	constexpr float kSinkDepth = 40.0f;
	constexpr float kBossSinkDepth = 120.0f;
}

EnemyStateDeath::EnemyStateDeath(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateDeath::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::Death);
}

void EnemyStateDeath::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy || pEnemy->IsDead()) return;

	const bool isBoss = pEnemy->IsBoss();

	//“|‚êI‚í‚Á‚½‚ç—n‚¯n‚ß‚é
	if (!isMelting_)
	{
		if (!pEnemy->IsAnimationEnd()) return;

		isMelting_ = true;
		EffectManager::GetInstance().Play(isBoss ? EffectManager::EffectType::BossMelt : EffectManager::EffectType::EnemyMelt, pEnemy->GetPos());
	}

	meltTimer_ += GameTime::GetDeltaTime();

	//æ‚É•‚­‚È‚èA‚»‚ÌŒã‚Å’¾‚İ‚È‚ª‚ç“§‚¯‚é
	const float meltTime = isBoss ? kBossMeltTime : kMeltTime;
	const float darkRate = (std::min)(meltTimer_ / kDarkenTime, 1.0f);
	const float sinkRate = std::clamp((meltTimer_ - kDarkenTime) / (meltTime - kDarkenTime), 0.0f, 1.0f);
	const float fadeRate = sinkRate * sinkRate;
	pEnemy->SetMelt(darkRate, (isBoss ? kBossSinkDepth : kSinkDepth) * sinkRate, fadeRate);

	//—n‚¯Ø‚Á‚½‚ç€–Sˆ—‚ğs‚¤
	if (meltTimer_ >= meltTime)
	{
		pEnemy->Death();
	}
}

void EnemyStateDeath::Exit()
{
}
