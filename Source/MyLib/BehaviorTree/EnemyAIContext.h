#pragma once
#include"Vector3.h"
#include "NoiseBoard.h"
#include <memory>

class EnemyBase;
class Player;
struct EnemyAIContext
{
    //参照
    //selfはこの敵AIの情報を持っている敵自身
    EnemyBase* pSelf = nullptr;

    //プレイヤーは敵とは別に破棄されることがあるので、消えたことに気づけるようweak_ptrで持つ
    std::weak_ptr<Player> targetPlayer;

    //知覚
    bool canSeePlayer = false;              //プレイヤーが見えているかどうか
    bool isAlert = false;                   //追跡中かどうか
    Vector3 lastKnownPlayerPos;             //最後にプレイヤーを見た座標
    float distanceToPlayer = 0.0f;          //プレイヤーとの距離
    float detectGauge = 0.0f;               //発見ゲージ(0から1、1で発見)
    bool isPlayerGrabbed = false;           //プレイヤーが掴まれているかどうか
    bool isGrabbing = false;                //自分がプレイヤーを掴んでいるかどうか
    Vector3 heardPos;                       //音が聞こえた位置
    float heardStrength = 0.0f;             //聞こえた音の強さ(0なら聞こえていない)
    NoiseBoard::NoiseType heardType = NoiseBoard::NoiseType::Action; //聞こえた音の種類
    float hearTurnTime = 0.0f;             //振り向てい止まっている時間
    float hearCoolDownTime = 0.0f;          //音を無視する時間

    //記憶
    float lostSightPlayerTime = 0.0f;       //プレイヤーを見失った時間

    //行動
    bool isAttacking = false;               //攻撃中かどうか
    float attackCooldown = 0.0f;            //攻撃のクールタイムの残り時間
    bool isStaggered = false;               //怯み中かどうか
    bool isScreaming = false;               //叫び中かどうか
    bool isSearching = false;               //見失った位置を調べている途中かどうか
    bool isParried = false;                 //パリィではじかれている途中かどうか
    bool isKnockedBack = false;             //ノックバック中かどうか
    bool isDamaged_ = false;                //ダメージ中かどうか
};
