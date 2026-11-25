#pragma once
#include "EnemyStateBase.h"
class BossStateClaw :public EnemyStateBase
{
public:
    BossStateClaw(std::weak_ptr<EnemyBase> pEnemy);
    ~BossStateClaw() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
private:
    enum class Phase
    {
        Run,    //‘–‚èŠñ‚è
        Claw,   //‚Ğ‚Á‚©‚«
        Lift,   //“–‚½‚Á‚½‚ç’Í‚ñ‚Å‚¿ã‚°
        Throw   //“Š‚°”ò‚Î‚µ
    };

    void ChangePhase(Phase nextPhase);

    Phase phase_ = Phase::Run;
    float runTime_ = 0.0f;

    //‚à‚¤“Š‚°‚½‚©‚Ç‚¤‚©
    bool isThrown_ = false;
};

