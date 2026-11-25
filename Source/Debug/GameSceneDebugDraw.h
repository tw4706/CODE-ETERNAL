#pragma once
#include "NoiseBoard.h"
#include <memory>
#include <vector>

class EnemyBase;
class EnemyAttackManager;

/// <summary>
/// GameScene のデバッグ表示(音のイベントの円と、床のグリッド、敵の攻撃権)
/// </summary>
class GameSceneDebugDraw
{
public:
	/// <summary>
	/// このフレームに出た音を、少しの間表示用に残す
	/// </summary>
	/// <param name="noiseBoard">このフレームの音のイベント</param>
	/// <param name="deltaTime">経過時間</param>
	void UpdateNoise(const NoiseBoard& noiseBoard, float deltaTime);

	/// <summary>
	/// 音のイベントの届く距離を床に円で描く
	/// </summary>
	void DrawNoise() const;

	/// <summary>
	/// 床にグリッド線を描く
	/// </summary>
	void DrawGrid() const;

	/// <summary>
	/// 敵の攻撃権を描く
	/// 持ち主は頭の上に赤い球とプレイヤーへの赤い線、攻撃権待ちの敵は頭の上に紫の球
	/// </summary>
	/// <param name="attackManager">敵の攻撃マネージャー</param>
	/// <param name="enemies">敵の一覧</param>
	/// <param name="playerPos">プレイヤーの位置</param>
	void DrawAttack(const EnemyAttackManager& attackManager, const std::vector<std::shared_ptr<EnemyBase>>& enemies, const Vector3& playerPos) const;

private:
	/// <summary>
	/// 表示中の音のイベント
	/// </summary>
	struct NoiseDebug
	{
		NoiseBoard::Noise noise;
		float time = 0.0f;	//残りの表示時間
	};
	std::vector<NoiseDebug> noiseDebugs_;
};
