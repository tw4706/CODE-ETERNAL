#pragma once
#include <string>
#include <unordered_map>

/// <summary>
/// 敵の種類ごとの
/// </summary>
struct EnemyParam
{
	//体
	int maxHp = 50;							//最大体力
	float moveSpeed = 50.0f;				//移動速度
	float modelScale = 0.9f;				//モデルの拡大率
	float modelOffsetY = 0.0f;				//モデルを上にずらす量(足が地面に埋まらないように)
	float colliderRadius = 30.0f;			//体のカプセルの半径
	float colliderHeight = 90.0f;			//体のカプセルの線分の長さ
	float colliderCenterY = 70.0f;			//体のカプセルの中心の高さ
	float headColliderRadius = 20.0f;		//頭の球の半径
	float hitBoxScale = 1.0f;				//部位ごとの判定(胴・腕・脚)の半径の倍率

	//視界
	float viewAngle = 100.0f;				//視野角
	float viewRange = 1000.0f;				//視認距離
	float chaseRange = 1500.0f;				//追跡中に見えているとみなす距離

	//攻撃
	float attackRange = 150.0f;				//攻撃を始める距離
	int attackDamage = 10;					//攻撃のダメージ
	float attackCooldown = 2.0f;			//攻撃後のクールタイム
	float attackHitStartFrame = 20.0f;		//攻撃判定が出始めるフレーム
	float attackHitEndFrame = 40.0f;		//攻撃判定が消えるフレーム
	float attackColliderRadius = 50.0f;		//攻撃判定の球の半径
	float attackColliderForward = 80.0f;	//攻撃判定を置く前方の距離
	float attackColliderHeight = 100.0f;	//攻撃判定を置く高さ

	//発見
	float stopChaseTime = 3.0f;				//見失ってから追跡をやめるまでの時間
	float detectTimeNear = 0.2f;			//発見ゲージが満タンになる時間・近い
	float detectTimeFar = 1.0f;				//発見ゲージが満タンになる時間・遠い
	float detectGaugeDecrease = 0.15f;		//発見ゲージが1秒で減る量
	float detectGaugeAfterLost = 0.6f;		//追跡をやめたときの発見ゲージ
	bool seeThroughDisguise = false;			//変装を見破るかどうか
	float hearingRate = 1.0f;				//音の聞こえやすさ(届く距離の倍率)
	float hearTurnTime = 1.5f;				//小さい音で振り向いて止まる時間
	float hearCooldown = 1.0f;				//小さい音のあと音を無視する時間
	float hearGaugeAdd = 0.15f;				//小さい音で発見ゲージが増える量
	float searchTurnTime = 0.7f;			//調べに行く前に音の方を向いて止まる時間
	float groanIntervalMin = 0.0f;			//うめき声の間隔の最短(秒・0で出さない)
	float groanIntervalMax = 0.0f;			//うめき声の間隔の最長

	//移動
	float moveLerpRate = 3.0f;				//目標の速度へ近づける速さ
};

/// <summary>
/// 敵のパラメータをCSVから読み込む
/// </summary>
/// <param name="path">CSVのパス</param>
/// <returns>種類名(TZombieなど)をキーにしたパラメータ</returns>
std::unordered_map<std::string, EnemyParam> LoadEnemyParams(const std::wstring& path);
