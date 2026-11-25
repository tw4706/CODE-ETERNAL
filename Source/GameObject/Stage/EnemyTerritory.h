#pragma once
#include "Vector3.h"
#include <memory>
#include <vector>

class EnemyBase;
class Stage;
struct Cell;

/// <summary>
/// 敵の持ち場。プレイヤーが持ち場にいて、ナビゲーターが話していないときだけ敵が気づく
/// </summary>
class EnemyTerritory
{
public:
	/// <summary>
	/// 持ち場を全部消す
	/// </summary>
	void Clear() { areas_.clear(); }

	/// <summary>
	/// 敵の持ち場を足す
	/// </summary>
	/// <param name="pEnemy">敵</param>
	/// <param name="min">持ち場の北西の角のマス</param>
	/// <param name="max">持ち場の南東の角のマス(このマスも含む)</param>
	/// <param name="stage">ステージ</param>
	void Add(const std::shared_ptr<EnemyBase>& pEnemy, const Cell& min, const Cell& max, const Stage& stage);

	/// <summary>
	/// 持ち場ごとに敵が気づけるかを決める
	/// </summary>
	/// <param name="playerPos">プレイヤーの位置</param>
	/// <param name="isTalking">ナビゲーターが話している途中か</param>
	void Update(const Vector3& playerPos, bool isTalking);

private:
	struct Area
	{
		std::weak_ptr<EnemyBase> pEnemy;
		Vector3 min;
		Vector3 max;
		bool isAwake = false;
	};

	std::vector<Area> areas_;
};
