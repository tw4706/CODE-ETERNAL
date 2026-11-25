#include "PlayerStateDamage.h"
#include "Player/Player.h"
#include "SoundManager.h"

PlayerStateDamage::PlayerStateDamage(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateDamage::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//‚Ì‚¯‚¼‚Á‚Ä‚¢‚éŠÔ‚Í–³“G
	pPlayer->SetDamaged(true);

	//ƒ_ƒ[ƒWó‘Ô‚É‘JˆÚ
	pPlayer->ChangeAnimation(Animation::AnimationState::Damage);

	//“®‚«‚ð’âŽ~
	pPlayer->StopMove();

	pPlayer->PlayVoice(SoundManager::VoiceType::Damage);
	SoundManager::GetInstance().PlaySe(SoundManager::SeType::PlayerHit);
	pPlayer->PlayPlayerBlood();
}

void PlayerStateDamage::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	if (pPlayer->IsAnimationEnd())
	{
		ReturnState();
	}
}

void PlayerStateDamage::Exit()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//“r’†‚Å”²‚¯‚½‚Æ‚«‚à–³“G‚ð‰ð‚­
	pPlayer->SetDamaged(false);
}
