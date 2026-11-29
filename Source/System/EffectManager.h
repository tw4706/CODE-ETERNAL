#pragma once
#include "Vector3.h"
#include <map>
#include <vector>

/// <summary>
/// エフェクトの読み込み・再生・削除をまとめて行う
/// </summary>
class EffectManager
{
public:
	/// <summary>
	/// エフェクトの種類
	/// </summary>
	enum class EffectType
	{
		KnifeBlood,			//ナイフの血
		MuzzleFlash,		//マズルフラッシュ
		WallBreak,			//壁が壊れる
		BossLandDust,		//ボス着地の土煙
		Parry,				//パリィ
		BloodHit,			//被弾の血
		ZombieTransform,	//変装
		ZombieRelease,		//変装解除
		KickHit,			//蹴りのヒット
		ItemPickup,			//アイテム取得
		BulletImpact,		//弾が壁に当たる
		HeadShotBlood,		//ヘッドショットの血
		FinishBlood,		//フィニッシュの最後の一撃
		PlayerBlood,		//プレイヤーの被弾
		ObjectLand,			//投げられた物の着地
		LandDust,			//投げられたプレイヤーの着地
		BossStun,			//ボスのスタン
		BossMelt,			//ボスが黒く溶ける
		RubbleDust,			//がれきの落下
		AttackWarning,		//攻撃の予兆
		EnemySpawn,			//敵の出現
		EnemyMelt,			//敵が黒く溶ける
		BloodFloor,			//床に残る血だまり
		GoalReach,			//ゴールに着いた
		DeathBloodPool,		//ザコが倒れたあとに広がる大きな血だまり
		BossDeathBlood,		//ボスが倒れたときの大量の血しぶき
		BossDownBlood,		//ボスのダウン中に傷から噴き出す血
	};

	/// <summary>
	/// インスタンスの取得
	/// </summary>
	static EffectManager& GetInstance();

	/// <summary>
	/// すべてのエフェクトの読み込み
	/// </summary>
	void LoadAll();

	/// <summary>
	/// 再生が終わったハンドルをリストから外す
	/// </summary>
	void Update();

	/// <summary>
	/// エフェクトの再生
	/// </summary>
	/// <param name="type">エフェクトの種類</param>
	/// <param name="pos">再生する位置</param>
	/// <param name="rot">回転(ラジアン)</param>
	/// <returns>再生中のハンドル。失敗したら-1</returns>
	int Play(EffectType type, const Vector3& pos, const Vector3& rot = Vector3());

	/// <summary>
	/// 再生中のエフェクトの位置を変える
	/// </summary>
	void SetPos(int handle, const Vector3& pos);

	/// <summary>
	/// 再生中のエフェクトの回転を変える
	/// </summary>
	void SetRot(int handle, const Vector3& rot);

	/// <summary>
	/// 再生中かどうか
	/// </summary>
	bool IsPlaying(int handle)const;

	/// <summary>
	/// エフェクトの停止
	/// </summary>
	void Stop(int handle);

	/// <summary>
	/// すべてのエフェクトの停止
	/// </summary>
	void StopAll();

	/// <summary>
	/// すべてのエフェクトの削除(Effkseer_Endの前に呼ぶ)
	/// </summary>
	void Release();

private:
	EffectManager() = default;

	//コピー禁止
	EffectManager(const EffectManager&) = delete;
	EffectManager& operator=(const EffectManager&) = delete;

	//種類ごとの読み込んだハンドル
	std::map<EffectType, int> effects_;

	//再生中のハンドル
	std::vector<int> handles_;
};
