#include "Goal.h"
#include "Stage.h"
#include "StageData.h"
#include "Enemy/EnemyBase.h"

void Goal::Init(const StageData& stageData, const Stage& stage)
{
	isEnabled_ = stageData.hasGoal;
	pos_ = stage.CellToWorld(stageData.goal.x, stageData.goal.y);
	radius_ = stageData.goalRadius * stage.GetCellSize();
}

void Goal::AddGuard(const std::shared_ptr<EnemyBase>& pEnemy)
{
	//ƒS[ƒ‹‚ğç‚é“G‚Ì’Ç‰Á
	guards_.push_back(pEnemy);
}

bool Goal::IsReached(const Vector3& playerPos) const
{
	Vector3 goalDistance = playerPos - pos_;
	goalDistance.y = 0.0f;

	//ƒS[ƒ‹‚ª—LŒø‚Èê‡‚Ì‚İtrue‚ğ•Ô‚·
	if (isEnabled_)
	{
		return goalDistance.LengthSq() < radius_ * radius_;
	}
	return false;
}

bool Goal::IsGuarded() const
{
	for (const auto& pGuard : guards_)
	{
		//Á‚¦‚Ä‚¢‚È‚¢A‚©‚Â“|‚ê‚Ä‚¢‚È‚¢“G‚ª1‘Ì‚Å‚à‚¢‚ê‚Îç‚ç‚ê‚Ä‚¢‚é
		const auto pEnemy = pGuard.lock();
		if (pEnemy && !pEnemy->IsDying()) return true;
	}
	return false;
}

void Goal::Draw() const
{
	//ƒS[ƒ‹‚Ì•`‰æ
	if (isEnabled_)
	{
		DrawSphere3D(pos_.ToDxlibVector(), radius_, 8, 0x00ff00, 0x00ff00, false);
	}
}
