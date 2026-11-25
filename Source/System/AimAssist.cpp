#include "AimAssist.h"
#include "Angle.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"
#include "Enemy/EnemyBase.h"
#include "Physics.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>

namespace
{
	//“G‚ğ‘I‚ÔŠp“x
	constexpr float kAssistAngle = DegToRad(10.0f);

	//Œ¸‘¬‚ªŒø‚­Šp“x
	constexpr float kSlowAngle = DegToRad(4.0f);

	//Å‘å‚Ì’iŠK‚Ì‚Æ‚«‚ÉŒ¸‘¬‚·‚éŠ„‡
	constexpr float kMaxSlow = 0.8f;

	//¡‚Ì“G‚ğ‘I‚Ñ‘±‚¯‚â‚·‚­‚·‚éŠp“x
	constexpr float kKeepTargetBonus = DegToRad(2.0f);

	//Ë’ö”ÍˆÍ
	constexpr float kAssistRange = 1000.0f;
}

AimAssist::AimAssist()
{
}

AimAssist::~AimAssist()
{
}

void AimAssist::Update(const Player& player, const PlayerCamera& camera, const std::vector<std::shared_ptr<EnemyBase>>& enemies, const Physics& physics, float strength)
{
	rateScale_ = 1.0f;
	yawAdd_ = 0.0f;
	pitchAdd_ = 0.0f;

	//\‚¦‚Ä‚¢‚È‚¢E•Ï‘•’†EƒIƒt‚È‚ç‰½‚à‚µ‚È‚¢
	bool isAiming = player.IsAiming() && !player.IsZombieModel() && strength > 0.0f;

	if (!isAiming)
	{
		pTarget_.reset();
		return;
	}

	//ƒJƒƒ‰‚Ì³–Ê
	const Vector3 cameraPos = camera.GetPos();
	const Vector3 forward = (camera.GetCameraTarget() - cameraPos).Normalize();

	//Šp“x‚ªˆê”Ô¬‚³‚¢“G‚ğ‘I‚Ô
	std::shared_ptr<EnemyBase> pTarget = nullptr;
	Vector3 targetDir;
	float targetAngle = 0.0f;
	float bestScore = kAssistAngle;
	const auto pPrevTarget = pTarget_.lock();

	for (const auto& pEnemy : enemies)
	{
		if (!pEnemy || pEnemy->IsDead()) continue;

		//“ª‚ğ‘_‚¤
		const Vector3 headPos = pEnemy->GetHeadPos();
		const Vector3 toEnemy = headPos - cameraPos;
		if (toEnemy.LengthSq() > kAssistRange * kAssistRange) continue;

		const Vector3 dir = toEnemy.Normalize();
		const float angle = std::acos(std::clamp(forward.Dot(dir), -1.0f, 1.0f));

		//¡‚Ì“G‚Í­‚µ‘I‚Î‚ê‚â‚·‚­‚·‚é
		const float score = (pEnemy == pPrevTarget) ? angle - kKeepTargetBonus : angle;
		if (score >= bestScore) continue;

		//•Ç‰z‚µ‚Ì“G‚Í‘I‚Î‚È‚¢
		auto hit = physics.Raycast(cameraPos, headPos, Collidable::Side::Player);
		if (hit.has_value() && hit->pOther != pEnemy.get()) continue;

		pTarget = pEnemy;
		targetDir = dir;
		targetAngle = angle;
		bestScore = score;
	}
	pTarget_ = pTarget;

	if (!pTarget) return;

	//Œ¸‘¬
	if (targetAngle < kSlowAngle)
	{
		rateScale_ = 1.0f - kMaxSlow * strength;
	}
}
