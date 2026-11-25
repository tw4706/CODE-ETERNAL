#pragma once
#include "EnemyStateBase.h"
class EnemyStateDeath :public EnemyStateBase
{
public:
    EnemyStateDeath(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateDeath() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

    //ƒ{ƒX‚ª“|‚ê‚Ä‚©‚ç—n‚¯Ø‚é‚Ü‚Å‚ÌŠÔ
    static constexpr float kBossMeltTime = 4.0f;

private:

    //“|‚êI‚í‚Á‚Ä—n‚¯‚Ä‚¢‚é“r’†‚©‚Ç‚¤‚©
    bool isMelting_ = false;

    //—n‚¯n‚ß‚Ä‚©‚ç‚ÌŠÔ
    float meltTimer_ = 0.0f;
};

