#include "BossIntroTrigger.h"
#include "Stage/Stage.h"
#include "Stage/StageData.h"
#include "Vector3.h"

void BossIntroTrigger::Init(const BossIntroData& data, const Stage& stage, bool isEnabled)
{
	isEnabled_ = isEnabled;
	isStarted_ = false;
	isTriggered_ = false;

	//ボスの登場演出のトリガーの線
	landZ_ = stage.CellToWorld(data.land.x, data.land.y).z;
	triggerZ_ = stage.CellToWorld(data.land.x, data.triggerY).z;
}

void BossIntroTrigger::Update(const Vector3& playerPos)
{
	isTriggered_ = false;

	//有効でないまたは開始している場合は何もしない
	if (!isEnabled_ || isStarted_)return;

	//着地点の側へ線を越えたら始める
	const float playerZ = playerPos.z;
	if ((playerZ - triggerZ_) * (landZ_ - triggerZ_) <= 0.0f) return;

	isStarted_ = true;
	isTriggered_ = true;
}
