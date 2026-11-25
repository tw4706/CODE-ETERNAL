#include "EnemyStateBase.h"
#include "Enemy/EnemyBase.h"

EnemyStateBase::EnemyStateBase(std::weak_ptr<EnemyBase> pEnemy) :
	pEnemy_(pEnemy)
{
}
