#pragma once
#include "EnemyStateBase.h"

class EnemyStateKnockback :public EnemyStateBase
{
public:
    EnemyStateKnockback(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateKnockback() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    //Œo‰ßŠÔ
    float time_ = 0.0f;

    //‚Á”ò‚Ñ‚Ì‰‘¬
    float flySpeed_ = 0.0f;

    //‹N‚«ã‚ª‚è’†‚©‚Ç‚¤‚©
    bool isGettingUp_ = false;
};
