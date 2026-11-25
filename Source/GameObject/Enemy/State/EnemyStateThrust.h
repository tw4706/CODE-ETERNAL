#pragma once
#include "EnemyStateBase.h"

/// <summary>
/// “Ë‚«UŒ‚‚ÌƒXƒe[ƒg(—­‚ß¨“Ë‚«¨d’¼¨–ß‚è)
/// </summary>
class EnemyStateThrust :public EnemyStateBase
{
public:

    //“Ë‚«UŒ‚‚Ì’iŠK
    enum class AttackPhase
    {
        Charge,     //—­‚ß
        Thrust,     //“Ë‚«
        Stiffness,  //d’¼
        Recover     //–ß‚è
    };

    EnemyStateThrust(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateThrust() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:

    /// <summary>
    /// ’iŠK‚ğØ‚è‘Ö‚¦‚ÄA‚»‚Ì’iŠK‚Ìn‚ß‚Ìˆ—‚ğs‚¤
    /// </summary>
    /// <param name="nextPhase">Ÿ‚Ì’iŠK</param>
    void ChangePhase(AttackPhase nextPhase);

    //¡‚Ì’iŠK
    AttackPhase phase_ = AttackPhase::Charge;

    //—­‚ß‚É“ü‚Á‚Ä‚©‚ç‚ÌŒo‰ßŠÔ
    float chargeTime_ = 0.0f;
};
