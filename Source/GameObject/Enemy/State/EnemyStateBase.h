#pragma once
#include "StateBase.h"
#include <memory>

class Vector3;
class EnemyBase;
class NavigationGrid;
class EnemyStateBase :public StateBase
{
public:
    EnemyStateBase(std::weak_ptr<EnemyBase> pEnemy);
    virtual ~EnemyStateBase() = default;

protected:
    //“G‚ÌãQÆ
    std::weak_ptr<EnemyBase> pEnemy_;
};

