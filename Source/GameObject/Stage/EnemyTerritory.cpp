#include "EnemyTerritory.h"
#include "Enemy/EnemyBase.h"
#include "Stage.h"
#include "StageData.h"
#include <algorithm>

void EnemyTerritory::Add(const std::shared_ptr<EnemyBase>& pEnemy, const Cell& min, const Cell& max, const Stage& stage)
{
	//マスの端まで広げる
	const Vector3 corner1 = stage.CellToWorld(min.x - 0.5f, min.y - 0.5f);
	const Vector3 corner2 = stage.CellToWorld(max.x + 0.5f, max.y + 0.5f);

	Area area;
	area.pEnemy = pEnemy;
	area.min = Vector3((std::min)(corner1.x, corner2.x), corner1.y, (std::min)(corner1.z, corner2.z));
	area.max = Vector3((std::max)(corner1.x, corner2.x), corner1.y, (std::max)(corner1.z, corner2.z));
	areas_.push_back(area);

	pEnemy->SetDormant(true);
}

void EnemyTerritory::Update(const Vector3& playerPos, bool isTalking)
{
	//倒された敵を外す
	std::erase_if(areas_, [](const Area& area) { return area.pEnemy.expired(); });

	for (Area& area : areas_)
	{
		const bool isInside =
			playerPos.x >= area.min.x && playerPos.x <= area.max.x &&
			playerPos.z >= area.min.z && playerPos.z <= area.max.z;

		//持ち場から出たら忘れる。入ったら話し終わってから気づく
		if (!isInside) area.isAwake = false;
		else if (!isTalking) area.isAwake = true;

		area.pEnemy.lock()->SetDormant(!area.isAwake);
	}
}
