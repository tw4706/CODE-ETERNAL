#pragma once

namespace SoundFalloff
{
	//min‚Ü‚Å‚Í1Amax‚Å0‚É‚È‚éŠ„‡
	inline float DistanceRate(float distance, float minDistance, float maxDistance)
	{
		if (distance <= minDistance)return 1.0f;
		if (distance >= maxDistance)return 0.0f;

		return  (maxDistance - distance) / (maxDistance - minDistance);
	}

	//•·‚±‚¦‚é‹­‚³(Š„‡‚Ì2æ)
	inline float Strength(float distance, float minDistance, float maxDistance)
	{
		const float rate = DistanceRate(distance, minDistance, maxDistance);

		return rate * rate;
	}
}