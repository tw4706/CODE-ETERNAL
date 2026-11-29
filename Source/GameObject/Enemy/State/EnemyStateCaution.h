#pragma once
#include "EnemyStateBase.h"
class EnemyStateCaution :public EnemyStateBase
{
public:
    EnemyStateCaution(std::weak_ptr<EnemyBase> pEnemy);
    ~EnemyStateCaution() = default;

    void Enter()  override;
    void Update() override;
    void Exit()   override;

private:
    /// <summary>
    /// 見失った位置を調べ終わったことにする
    /// </summary>
    void FinishSearch(EnemyBase& enemy);

    /// <summary>
    /// 叫び声を止める
    /// </summary>
    void StopScreamSe();

    //見回しを始めたときの向き
    float lookBaseYaw_ = 0.0f;
    //見回しの経過時間
    float lookTime_ = 0.0f;
    //見回し中かどうか
    bool isLooking_ = false;
    //見失った位置を調べ終わったかどうか
    bool isSearchDone_ = false;
    //見失ってから調べている時間
    float searchTime_ = 0.0f;

    //パスを作り出すタイマー
    float createPathTime_ = 0.0f;

    //鳴らしている叫び声のハンドル
    int screamSeHandle_ = -1;
};

