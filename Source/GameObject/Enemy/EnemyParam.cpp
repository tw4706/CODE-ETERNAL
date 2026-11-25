#include "EnemyParam.h"
#include "CSV.h"
#include <cassert>

std::unordered_map<std::string, EnemyParam> LoadEnemyParams(const std::wstring& path)
{
	const CSV::Table csv = CSV::Read(path);

	std::unordered_map<std::string, EnemyParam> params;
	if (csv.empty()) return params;

	//列名から列番号を一度だけ調べておく
	auto column = [&csv](const std::string& name)
		{
			int index = CSV::FindColumn(csv, name);
			assert(index != -1 && "EnemyParam.csvに列がありません");
			return index;
		};
	const int typeCol = column("Type");
	const int maxHpCol = column("MaxHp");
	const int moveSpeedCol = column("MoveSpeed");
	const int modelScaleCol = column("ModelScale");
	const int modelOffsetYCol = column("ModelOffsetY");
	const int colliderRadiusCol = column("ColliderRadius");
	const int colliderHeightCol = column("ColliderHeight");
	const int colliderCenterYCol = column("ColliderCenterY");
	const int headColliderRadiusCol = column("HeadColliderRadius");
	const int hitBoxScaleCol = column("HitBoxScale");
	const int viewAngleCol = column("ViewAngle");
	const int viewRangeCol = column("ViewRange");
	const int chaseRangeCol = column("ChaseRange");
	const int attackRangeCol = column("AttackRange");
	const int attackDamageCol = column("AttackDamage");
	const int attackCooldownCol = column("AttackCooldown");
	const int attackHitStartFrameCol = column("AttackHitStartFrame");
	const int attackHitEndFrameCol = column("AttackHitEndFrame");
	const int attackColliderRadiusCol = column("AttackColliderRadius");
	const int attackColliderForwardCol = column("AttackColliderForward");
	const int attackColliderHeightCol = column("AttackColliderHeight");
	const int stopChaseTimeCol = column("StopChaseTime");
	const int detectTimeNearCol = column("DetectTimeNear");
	const int detectTimeFarCol = column("DetectTimeFar");
	const int detectGaugeDecreaseCol = column("DetectGaugeDecrease");
	const int detectGaugeAfterLostCol = column("DetectGaugeAfterLost");
	const int moveLerpRateCol = column("MoveLerpRate");
	const int seeThroughDisguiseCol = column("SeeThroughDisguise");
	const int hearingRateCol = column("HearingRate");
	const int hearTurnTimeCol = column("HearTurnTime");
	const int hearCooldownCol = column("HearCooldown");
	const int hearGaugeAddCol = column("HearGaugeAdd");
	const int searchTurnTimeCol = column("SearchTurnTime");
	const int groanIntervalMinCol = column("GroanIntervalMin");
	const int groanIntervalMaxCol = column("GroanIntervalMax");

	//2行目からが敵1種類ずつのデータ
	for (size_t i = 1; i < csv.size(); ++i)
	{
		const CSV::Row& row = csv[i];
		auto toInt = [&row](int col) { return CSV::ToInt(CSV::GetCell(row, col)); };
		auto toFloat = [&row](int col) { return CSV::ToFloat(CSV::GetCell(row, col)); };

		EnemyParam param;
		param.maxHp = toInt(maxHpCol);
		param.moveSpeed = toFloat(moveSpeedCol);
		param.modelScale = toFloat(modelScaleCol);
		param.modelOffsetY = toFloat(modelOffsetYCol);
		param.colliderRadius = toFloat(colliderRadiusCol);
		param.colliderHeight = toFloat(colliderHeightCol);
		param.colliderCenterY = toFloat(colliderCenterYCol);
		param.headColliderRadius = toFloat(headColliderRadiusCol);
		param.hitBoxScale = toFloat(hitBoxScaleCol);
		param.viewAngle = toFloat(viewAngleCol);
		param.viewRange = toFloat(viewRangeCol);
		param.chaseRange = toFloat(chaseRangeCol);
		param.attackRange = toFloat(attackRangeCol);
		param.attackDamage = toInt(attackDamageCol);
		param.attackCooldown = toFloat(attackCooldownCol);
		param.attackHitStartFrame = toFloat(attackHitStartFrameCol);
		param.attackHitEndFrame = toFloat(attackHitEndFrameCol);
		param.attackColliderRadius = toFloat(attackColliderRadiusCol);
		param.attackColliderForward = toFloat(attackColliderForwardCol);
		param.attackColliderHeight = toFloat(attackColliderHeightCol);
		param.stopChaseTime = toFloat(stopChaseTimeCol);
		param.detectTimeNear = toFloat(detectTimeNearCol);
		param.detectTimeFar = toFloat(detectTimeFarCol);
		param.detectGaugeDecrease = toFloat(detectGaugeDecreaseCol);
		param.detectGaugeAfterLost = toFloat(detectGaugeAfterLostCol);
		param.moveLerpRate = toFloat(moveLerpRateCol);
		param.seeThroughDisguise = toInt(seeThroughDisguiseCol) != 0;
		param.hearingRate = toFloat(hearingRateCol);
		param.hearTurnTime = toFloat(hearTurnTimeCol);
		param.hearCooldown = toFloat(hearCooldownCol);
		param.hearGaugeAdd = toFloat(hearGaugeAddCol);
		param.searchTurnTime = toFloat(searchTurnTimeCol);
		param.groanIntervalMin = toFloat(groanIntervalMinCol);
		param.groanIntervalMax = toFloat(groanIntervalMaxCol);

		params[CSV::GetCell(row, typeCol)] = param;
	}

	return params;
}
