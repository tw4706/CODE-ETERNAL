#include "PlayerStateKick.h"
#include "Player/Player.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"
#include "SoundManager.h"

PlayerStateKick::PlayerStateKick(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateKick::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//R‚è‚ÌŠJŽn
	pPlayer->StartKick();

	//‚Ü‚¸‚Í‘–‚èŠñ‚é
	pPlayer->ChangeAnimation(Animation::AnimationState::KickApproach);
	isApproaching_ = true;
	approachTime_ = 0.0f;
}

void PlayerStateKick::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	if (isApproaching_)
	{
		UpdateRunToTarget();
		return;
	}

	//R‚è‚ÌƒAƒjƒ[ƒVƒ‡ƒ“‚ªI‚í‚Á‚½‚çŒ³‚Ìó‘Ô‚É–ß‚é
	if (pPlayer->IsAnimationEnd())
	{
		ReturnState();
		return;
	}
}

void PlayerStateKick::Exit()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//”í’e‚È‚Ç‚Å“r’†‚Å”²‚¯‚½‚Æ‚«‚àR‚è‚ðI‚í‚ç‚¹‚é
	pPlayer->EndKick();
}

void PlayerStateKick::UpdateRunToTarget()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	approachTime_ += GameTime::GetDeltaTime();

	//‘–‚èŠñ‚è‚Ì‘¬‚³‚âR‚é‹——£‚ÍPlayerParam.csv‚Ì’l‚ðŽg‚¤
	const PlayerParam& param = pPlayer->GetParam();

	//‘–‚èŠñ‚Á‚Ä‚¢‚éŠÔ‚É‘ŠŽè‚ª“|‚ê‚½‚çR‚è‚ð‚â‚ß‚é
	//‹¯‚Ý‚ªØ‚ê‚½‚¾‚¯‚È‚ç‚»‚Ì‚Ü‚ÜR‚é
	auto pTarget = pPlayer->GetKickTarget();
	if (!pTarget || pTarget->IsDying())
	{
		ReturnState();
		return;
	}

	//\•ª‹ß‚Ã‚¢‚½‚©AŽžŠÔØ‚ê‚È‚çR‚é
	const bool isArrived = pPlayer->RunToTarget(pTarget->GetPos(), param.kickDistance);
	if (isArrived || approachTime_ >= param.kickMaxApproachTime)
	{
		StartKickAttack();
	}
}

void PlayerStateKick::StartKickAttack()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	isApproaching_ = false;

	//‚»‚Ìê‚ÅŽ~‚Ü‚Á‚ÄR‚é
	pPlayer->StopMove();
	pPlayer->ChangeAnimation(Animation::AnimationState::Kick);
	pPlayer->PlayVoice(SoundManager::VoiceType::Kick);

	//‘ŠŽè‚Ì•û‚ðŒü‚¢‚ÄUŒ‚‚ðŠJŽn‚·‚é
	pPlayer->StartKickAttack();
}
