#include "BossWall.h"
#include "Stage/StageData.h"
#include "Matrix4x4.h"
#include "EffectManager.h"
#include "SoundManager.h"

namespace
{
	//壁が壊れるエフェクトを出す高さ
	constexpr float kBreakEffectHeight = 200.0f;
}

BossWall::BossWall()
{
}

BossWall::~BossWall()
{
}

void BossWall::Init(const BossWallData& data, const Vector3& pos)
{
	pos_ = pos;
	isBroken_ = false;

	//壊れる前と後のモデルを同じ位置に置く
	const Matrix4x4 mat = Matrix4x4::Translate(pos_.x, pos_.y, pos_.z);
	model_.Load(data.drawModelPath.c_str());
	model_.SetMatrix(mat);
	brokenModel_.Load(data.brokenModelPath.c_str());
	brokenModel_.SetMatrix(mat);
}

void BossWall::Draw()
{
	if (isBroken_) brokenModel_.Draw();
	else model_.Draw();
}

void BossWall::Break()
{
	isBroken_ = true;

	SoundManager::GetInstance().PlaySe(SoundManager::SeType::WallBreak);
	EffectManager::GetInstance().Play(EffectManager::EffectType::WallBreak, pos_ + Vector3(0.0f, kBreakEffectHeight, 0.0f));
}
