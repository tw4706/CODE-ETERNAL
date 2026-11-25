#pragma once
#include <DxLib.h>

/// <summary>
/// 度をラジアンに変換する
/// </summary>
/// <param name="deg">角度(度)</param>
/// <returns>角度(ラジアン)</returns>
constexpr float DegToRad(float deg)
{
	return deg * DX_PI_F / 180.0f;
}

/// <summary>
/// 角度を-PI~PIに収める
/// </summary>
/// <param name="rad">角度(ラジアン)</param>
/// <returns>-PI~PIの角度</returns>
inline float WrapAngle(float rad)
{
	while (rad > DX_PI_F)  rad -= 2 * DX_PI_F;
	while (rad < -DX_PI_F) rad += 2 * DX_PI_F;
	return rad;
}
