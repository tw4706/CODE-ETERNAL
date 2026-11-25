#pragma once
#include "EnemyStateBase.h"

/// <summary>
/// 怯み状態(ヘッドショットされたとき)
/// 怯みのアニメーションが終わるまでその場で止まる
/// この間はプレイヤーが蹴りを出せる
/// </summary>
class EnemyStateStagger :public EnemyStateBase
{
public:
    EnemyStateStagger(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateStagger() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;
};
