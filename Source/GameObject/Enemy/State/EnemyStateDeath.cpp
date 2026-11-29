#include "EnemyStateDeath.h"
#include "Enemy/EnemyBase.h"
#include "EffectManager.h"
#include "SoundManager.h"
#include "GameTime.h"
#include <algorithm>
#include <DxLib.h>

namespace
{
	//•‚­‚È‚èØ‚é‚Ü‚Å‚ÌŠÔ
	constexpr float kDarkenTime = 0.6f;

	//ƒUƒR‚ª“|‚ê‚Ä‚©‚ç—n‚¯Ø‚é‚Ü‚Å‚ÌŠÔ
	constexpr float kMeltTime = 2.4f;

	//—n‚¯Ø‚é‚Ü‚Å‚É°‚Ö’¾‚Ş[‚³
	constexpr float kSinkDepth = 40.0f;
	constexpr float kBossSinkDepth = 120.0f;

	//ŒŒ‚ÌŒü‚«‚ğ‚Î‚ç‚Â‚©‚¹‚é‚Æ‚«‚ÌA1ü‚Ì•ª‚¯•û
	constexpr int kRandomYawDiv = 360;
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

	//’f–––‚
	const auto voice = pEnemy->IsBoss() ? SoundManager::SeType::BossDeathVoice : SoundManager::SeType::EnemyDeath;
	SoundManager::GetInstance().PlaySe3D(voice, pEnemy->GetHeadPos());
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

		//“|‚êØ‚Á‚½‚Æ‚±‚ë‚ÅŒŒ‚ğo‚·BŒü‚«‚Í–ˆ‰ñ‚Î‚ç‚Â‚©‚¹‚é
		const float randomYaw = static_cast<float>(GetRand(kRandomYawDiv)) / kRandomYawDiv * DX_TWO_PI_F;
		if (isBoss)
		{
			//ƒ{ƒX‚Íñ‚©‚ç‘å—Ê‚ÌŒŒ‚µ‚Ô‚«‚ğã‚°A‹‘Ì‚ª“|‚ê‚½“y‰Œ‚ğo‚·
			EffectManager::GetInstance().Play(EffectManager::EffectType::BossDeathBlood, pEnemy->GetNeckPos(), Vector3(0.0f, randomYaw, 0.0f));
			EffectManager::GetInstance().Play(EffectManager::EffectType::BossLandDust, pEnemy->GetPos());
			SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::BossDeathDown, pEnemy->GetPos());
		}
		else
		{
			//ƒUƒR‚Í‘Ì‚Ì‰º‚É‘å‚«‚ÈŒŒ‚¾‚Ü‚è‚ğL‚°‚é
			EffectManager::GetInstance().Play(EffectManager::EffectType::DeathBloodPool, pEnemy->GetPos(), Vector3(0.0f, randomYaw, 0.0f));
		}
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
