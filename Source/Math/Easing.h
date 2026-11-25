#pragma once
#include <cmath>

namespace Easing
{
	//‚ä‚Á‚­‚è“®‚«o‚·
	inline float InCubic(float t) { return t * t * t; }

	//‚ä‚Á‚­‚è~‚Ü‚é
	inline float OutCubic(float t) 
	{
		const float u = 1.0f - t;
		return 1.0f - u * u * u;
	}

	//‚ä‚Á‚­‚è“®‚«o‚µ‚ÄA‚ä‚Á‚­‚è~‚Ü‚é
	inline float InOutCubic(float t)
	{
		return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
	}
}