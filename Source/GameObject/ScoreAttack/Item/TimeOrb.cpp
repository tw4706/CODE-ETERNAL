#include "TimeOrb.h"
#include"ScoreAttack/TimeLimit.h"

namespace
{
	//ƒ‚ƒfƒ‹‚ÌƒpƒX‚ÆŠg‘å—¦
	const wchar_t* kModelPath = L"Data/MV1/Time.mv1";
	constexpr float kModelScale = 0.5f;
}

TimeOrb::TimeOrb(float time, TimeLimit&timeLimit):
	time_(time),
	timeLimit_(timeLimit)
{
}

TimeOrb::~TimeOrb()
{
}

void TimeOrb::Init()
{
	ItemBase::Init();

	LoadModel(kModelPath, kModelScale);
}

void TimeOrb::ApplyEffect(Player& player)
{
	//§ŒÀŠÔ‚Ì‰ÁZ
	timeLimit_.AddTime(time_);
}
const wchar_t* TimeOrb::GetModelPath()
{
	return kModelPath;
}