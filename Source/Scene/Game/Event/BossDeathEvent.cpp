#include "BossDeathEvent.h"
#include "Camera/PlayerCamera.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"
#include "Fade.h"
#include "Enemy/State/EnemyStateDeath.h"

namespace
{
	//€–SƒAƒjƒ[ƒVƒ‡ƒ“‚ÌŠÔ
	constexpr float kDeathAnimationTime = 4.57f;

	//‘Ò‚ÂŠÔ
	constexpr float kWaitTime = 1.0f;
}

BossDeathEvent::BossDeathEvent()
{
}

BossDeathEvent::~BossDeathEvent()
{
}

void BossDeathEvent::Init(std::shared_ptr<EnemyBase> pBoss, Fade& fade, PlayerCamera& camera)
{
	pBoss_ = pBoss;
	pFade_ = &fade;
	waitTime_ = 0.0f;

	pFade_->StartFadeOut();
	phase_ = Phase::FadeOut;
	camera_ = &camera;
}

void BossDeathEvent::Update()
{
	switch (phase_)
	{
	case Phase::FadeOut:
		//ˆÃ‚­‚È‚è‚«‚Á‚½‚ç“|‚ên‚ß‚é
		if (pFade_->IsFadeOutEnd())
		{
			isHidePlayer_= true;
			pBoss_->OnDeath();
			pFade_->StartFadeIn();
			phase_ = Phase::Play;

			//“|‚ê‚Ä‚©‚ç—n‚¯Ø‚é‚Ü‚Å‰f‚·
			camera_->StartDefeatEvent(pBoss_->GetPos(), kDeathAnimationTime + EnemyStateDeath::kBossMeltTime);
		}
		break;

	case Phase::Play:
		//—n‚¯‚«‚Á‚½‚ç­‚µ‘Ò‚Â
		if (pBoss_->IsDead())
		{
			phase_ = Phase::Wait;
		}
		break;
	case Phase::Wait:
		waitTime_ += GameTime::GetDeltaTime();

		if (waitTime_ >= kWaitTime)
		{
			phase_ = Phase::End;
		}

		break;
	case Phase::End:
		break;
	}
}