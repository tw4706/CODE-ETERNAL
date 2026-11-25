#include "ShadowMap.h"
#include <algorithm>
#include <DxLib.h>
#include <cmath>

namespace
{
	//キャラクターの影のシャドウマップの解像度
	constexpr int kShadowMapSize = 2048;

	//影を落とすライトの向き。ほぼ真上からにして足元に影が出るようにする
	const VECTOR kShadowLightDir = VGet(0.3f, -1.0f, 0.2f);

	//プレイヤーを中心に影を描く範囲
	constexpr float kShadowAreaHalfWidth = 1500.0f;
	constexpr float kShadowAreaBottom = -300.0f;
	constexpr float kShadowAreaTop = 600.0f;
}

ShadowMap::~ShadowMap()
{
	//影のシャドウマップを解放する
	if (handle_ != -1)
	{
		SetUseShadowMap(0, -1);
		DeleteShadowMap(handle_);
	}
}

void ShadowMap::Init()
{
	//キャラクターの影用のシャドウマップを作る
	if (handle_ == -1)
	{
		handle_ = MakeShadowMap(kShadowMapSize, kShadowMapSize);
		SetShadowMapLightDirection(handle_, kShadowLightDir);
	}
}

void ShadowMap::BeginDraw(const Vector3& center)
{
	//範囲の1テクセル分の大きさ。中心をこの単位でずらすと、動いたときに影の縁がちらつかない
	const float texel = kShadowAreaHalfWidth * 2.0f / kShadowMapSize;
	const Vector3 pos = center;
	const float cx = std::floor(pos.x / texel) * texel;
	const float cz = std::floor(pos.z / texel) * texel;

	//プレイヤーの周りだけを影の範囲にする
	SetShadowMapDrawArea(handle_,
		VGet(cx - kShadowAreaHalfWidth, pos.y + kShadowAreaBottom, cz - kShadowAreaHalfWidth),
		VGet(cx + kShadowAreaHalfWidth, pos.y + kShadowAreaTop, cz + kShadowAreaHalfWidth));

	//影を落とすキャラクターをシャドウマップに書き込む
	ShadowMap_DrawSetup(handle_);
}

void ShadowMap::EndDraw()
{
	ShadowMap_DrawEnd();
}

void ShadowMap::Apply() const
{
	//ここから描くモデルに影を落とす
	SetUseShadowMap(0, handle_);
}

void ShadowMap::Unapply() const
{
	//ここからは影を使わない
	SetUseShadowMap(0, -1);
}
