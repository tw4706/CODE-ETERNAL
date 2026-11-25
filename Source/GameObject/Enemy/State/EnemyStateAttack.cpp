#include "EnemyStateAttack.h"
#include "Enemy/EnemyBase.h"

EnemyStateAttack::EnemyStateAttack(std::weak_ptr<EnemyBase> pEnemy) :
	EnemyStateBase(pEnemy)
{
}

void EnemyStateAttack::Enter()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	pEnemy->ChangeAnimation(Animation::AnimationState::EnemyAttack);

	//UŒ‚‚ðŽn‚ß‚é‚Æ‚«‚ÉƒvƒŒƒCƒ„[‚Ì•û‚ðŒü‚­
	//UŒ‚’†‚ÍŒü‚«‚ðŒÅ’è‚·‚é
	pEnemy->RotateToPlayer(true);

	//UŒ‚‚ðŽn‚ß‚½‚±‚Æ‚ð’Ê’m
	pEnemy->OnAttackStart();

	//‘¬“x‚ðƒŠƒZƒbƒg‚µ‚ÄŠ®‘S‚É’âŽ~
	pEnemy->StopMove();
}

void EnemyStateAttack::Update()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//UŒ‚‚ÌƒAƒjƒ[ƒVƒ‡ƒ“‚ªÅŒã‚Ü‚ÅÄ¶‚³‚ê‚½‚çUŒ‚I—¹‚ð’Ê’m
	if (pEnemy->IsAnimationEnd())
	{
		pEnemy->OnAttackEnd();
	}
}

void EnemyStateAttack::Exit()
{
	auto pEnemy = pEnemy_.lock();
	if (!pEnemy) return;

	//”í’e‚È‚Ç‚ÅUŒ‚‚ª“r’†‚Å’†’f‚³‚ê‚½‚Æ‚«‚àUŒ‚‚ðI—¹‚³‚¹‚é
	pEnemy->OnAttackEnd();
}
