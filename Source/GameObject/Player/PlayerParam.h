#pragma once
#include <string>

/// <summary>
/// プレイヤーのパラメータ(data/CSV/PlayerParam.csvから読み込む)
/// 初期値はCSVを作ったときの値
/// </summary>
struct PlayerParam
{
	//体力・移動
	int maxHp = 100;					//最大体力
	float moveSpeed = 150.0f;			//歩く速さ
	float runSpeedRate = 2.0f;			//走るときの速さの倍率
	float zombieWalkSpeedRate = 1.0f;	//変装中に歩くときの速さの倍率
	float zombieRunSpeedRate = 2.0f;	//変装中に走るときの速さの倍率

	//射撃
	int shotDamage = 10;				//弾のダメージ
	int maxAmmo = 10;					//マガジンの弾数
	int startReserveAmmo = 3000;		//最初に持っている予備の弾数
	float shootRange = 5000.0f;			//射程(レイの長さ)
	float recoilPitchDeg = 2.0f;		//撃ったときにカメラが跳ね上がる角度(度)
	float reloadEndSeRate = 0.75f;		//リロードの終わりの音を鳴らすアニメーションの進み具合(0から1)

	//ナイフ
	int knifeDamage = 10;				//ナイフのダメージ
	int knifeMaxCombo = 2;				//ナイフの最大コンボ数
	float knifeHitStartFrame = 5.0f;	//攻撃判定が出始めるフレーム
	float knifeHitEndFrame = 15.0f;		//攻撃判定が消えるフレーム
	float knifeColliderRadius = 100.0f;	//攻撃判定の球の半径
	float knifeColliderForward = 80.0f;	//攻撃判定を置く前方の距離
	float knifeColliderHeight = 100.0f;	//攻撃判定を置く高さ

	//蹴り
	int kickDamage = 30;				//蹴りのダメージ
	float kickRange = 450.0f;			//蹴りボタンが出る距離
	float kickApproachSpeedRate = 4.0f;	//走り寄るときの速さの倍率
	float kickDistance = 100.0f;		//この距離まで近づいたら蹴る
	float kickMaxApproachTime = 1.0f;	//走り寄りの最大時間
	float kickShakeTime = 0.25f;		//蹴りが当たったときのカメラシェイクの時間
	float kickShakePower = 4.0f;		//蹴りが当たったときのカメラシェイクの強さ
	float kickHitStopTime = 0.08f;		//蹴りが当たったときのヒットストップの時間
	float kickKnockbackSpeed = 900.0f;	//蹴られた敵が吹っ飛ぶ初速
	float kickKnockbackTime = 0.5f;		//蹴られた敵が滑る時間
	float kickHitStartFrame = 9.0f;		//蹴りの攻撃判定が出始めるフレーム
	float kickHitEndFrame = 15.0f;		//蹴りの攻撃判定が消えるフレーム

	//変装
	float disguiseTime = 10.0f;			//変装の効果時間
	float disguiseCooldown = 30.0f;		//変装が解けてから、また使えるようになるまでの時間
	float zombieHitStartFrame = 20.0f;	//変装中の攻撃の判定が出始めるフレーム
	float zombieHitEndFrame = 40.0f;	//変装中の攻撃の判定が消えるフレーム

	//掴み
	int struggleDamage = 20;			//掴みを振りほどいたときに敵に与えるダメージ
	int grabFailDamage = 20;			//掴みを振りほどけなかったときに受けるダメージ
	float throwSpeed = 500.0f;			//ボスに投げられたときの横の速さ
	float throwUpSpeed = 120.0f;		//ボスに投げられたときの上向きの速さ

	//当たり判定
	float colliderRadius = 30.0f;		//体のカプセルの半径
	float colliderHeight = 110.0f;		//体のカプセルの線分の長さ
	float colliderCenterY = 85.0f;		//体のカプセルの中心の高さ

	//敵に聞こえる音(届く距離)
	float gunshotNoise = 2500.0f;		//銃声
	float emptyShotNoise = 200.0f;		//弾切れの空撃ち
	float knifeNoise = 300.0f;			//ナイフを振る
	float reloadNoise = 400.0f;			//リロード
	float kickNoise = 500.0f;			//蹴りが当たる
};

/// <summary>
/// プレイヤーのパラメータをCSVから読み込む
/// </summary>
/// <param name="path">CSVのパス</param>
PlayerParam LoadPlayerParam(const std::wstring& path);
