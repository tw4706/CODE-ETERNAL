#include "PlayerParam.h"
#include "CSV.h"

PlayerParam LoadPlayerParam(const std::wstring& path)
{
	const CSV::Table csv = CSV::Read(path);

	PlayerParam param;

	//体力・移動
	param.maxHp = CSV::GetInt(csv, "MaxHp");
	param.moveSpeed = CSV::GetFloat(csv, "MoveSpeed");
	param.runSpeedRate = CSV::GetFloat(csv, "RunSpeedRate");
	param.zombieWalkSpeedRate = CSV::GetFloat(csv, "ZombieWalkSpeedRate");
	param.zombieRunSpeedRate = CSV::GetFloat(csv, "ZombieRunSpeedRate");

	//射撃
	param.shotDamage = CSV::GetInt(csv, "ShotDamage");
	param.maxAmmo = CSV::GetInt(csv, "MaxAmmo");
	param.startReserveAmmo = CSV::GetInt(csv, "StartReserveAmmo");
	param.shootRange = CSV::GetFloat(csv, "ShootRange");
	param.recoilPitchDeg = CSV::GetFloat(csv, "RecoilPitchDeg");
	param.reloadEndSeRate = CSV::GetFloat(csv, "ReloadEndSeRate");

	//ナイフ
	param.knifeDamage = CSV::GetInt(csv, "KnifeDamage");
	param.knifeMaxCombo = CSV::GetInt(csv, "KnifeMaxCombo");
	param.knifeHitStartFrame = CSV::GetFloat(csv, "KnifeHitStartFrame");
	param.knifeHitEndFrame = CSV::GetFloat(csv, "KnifeHitEndFrame");
	param.knifeColliderRadius = CSV::GetFloat(csv, "KnifeColliderRadius");
	param.knifeColliderForward = CSV::GetFloat(csv, "KnifeColliderForward");
	param.knifeColliderHeight = CSV::GetFloat(csv, "KnifeColliderHeight");

	//蹴り
	param.kickDamage = CSV::GetInt(csv, "KickDamage");
	param.kickRange = CSV::GetFloat(csv, "KickRange");
	param.kickApproachSpeedRate = CSV::GetFloat(csv, "KickApproachSpeedRate");
	param.kickDistance = CSV::GetFloat(csv, "KickDistance");
	param.kickMaxApproachTime = CSV::GetFloat(csv, "KickMaxApproachTime");
	param.kickShakeTime = CSV::GetFloat(csv, "KickShakeTime");
	param.kickShakePower = CSV::GetFloat(csv, "KickShakePower");
	param.kickHitStopTime = CSV::GetFloat(csv, "KickHitStopTime");
	param.kickKnockbackSpeed = CSV::GetFloat(csv, "KickKnockbackSpeed");
	param.kickKnockbackTime = CSV::GetFloat(csv, "KickKnockbackTime");
	param.kickHitStartFrame = CSV::GetFloat(csv, "KickHitStartFrame");
	param.kickHitEndFrame = CSV::GetFloat(csv, "KickHitEndFrame");

	//変装
	param.disguiseTime = CSV::GetFloat(csv, "DisguiseTime");
	param.disguiseCooldown = CSV::GetFloat(csv, "DisguiseCooldown");
	param.zombieHitStartFrame = CSV::GetFloat(csv, "ZombieHitStartFrame");
	param.zombieHitEndFrame = CSV::GetFloat(csv, "ZombieHitEndFrame");

	//掴み
	param.struggleDamage = CSV::GetInt(csv, "StruggleDamage");
	param.grabFailDamage = CSV::GetInt(csv, "GrabFailDamage");
	param.throwSpeed = CSV::GetFloat(csv, "ThrowSpeed");
	param.throwUpSpeed = CSV::GetFloat(csv, "ThrowUpSpeed");

	//当たり判定
	param.colliderRadius = CSV::GetFloat(csv, "ColliderRadius");
	param.colliderHeight = CSV::GetFloat(csv, "ColliderHeight");
	param.colliderCenterY = CSV::GetFloat(csv, "ColliderCenterY");

	//敵に聞こえる音(届く距離)
	param.gunshotNoise = CSV::GetFloat(csv, "GunshotNoise");
	param.emptyShotNoise = CSV::GetFloat(csv, "EmptyShotNoise");
	param.knifeNoise = CSV::GetFloat(csv, "KnifeNoise");
	param.reloadNoise = CSV::GetFloat(csv, "ReloadNoise");
	param.kickNoise = CSV::GetFloat(csv, "KickNoise");

	return param;
}
