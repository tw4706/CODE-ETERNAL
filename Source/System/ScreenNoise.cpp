#include "ScreenNoise.h"
#include "Game.h"
#include <DxLib.h>

namespace
{
	//‚´‚ç‚Â‚«‚Ì—±‚Ì”‚Æ‘å‚«‚³
	constexpr int kGrainNum = 400;
	constexpr int kGrainSize = 2;
	constexpr int kGrainAlpha = 40;

	//‘–¸ü‚ÌŠÔŠu‚Æ”Z‚³
	constexpr int kScanLineInterval = 3;
	constexpr int kScanLineAlpha = 40;

	//—¬‚ê‚é‘Ñ‚Ì‚‚³E‘¬‚³E”Z‚³
	constexpr int kBandHeight = 80;
	constexpr int kBandSpeed = 2;
	constexpr int kBandAlpha = 10;

	//Žl‹÷‚ÌˆÃ‚³(’i”E1’i‚Ì•Eˆê”ÔŠO‚Ì”Z‚³)
	constexpr int kVignetteSteps = 20;
	constexpr int kVignetteStepWidth = 8;
	constexpr int kVignetteMaxAlpha = 160;

	//‚¿‚ç‚Â‚«‚ÌŠÔŠuE’·‚³E”Z‚³
	constexpr int kFlickerWaitMin = 90;
	constexpr int kFlickerWaitRange = 240;
	constexpr int kFlickerFrameMin = 2;
	constexpr int kFlickerFrameRange = 4;
	constexpr int kFlickerAlpha = 110;
}

void ScreenNoise::Update()
{
	bandY_ = (bandY_ + kBandSpeed) % (Game::kScreenHeight + kBandHeight);

	if (flickerFrame_ > 0)
	{
		flickerFrame_--;
		return;
	}

	flickerWait_--;
	if (flickerWait_ > 0) return;

	flickerFrame_ = kFlickerFrameMin + GetRand(kFlickerFrameRange);
	flickerWait_ = kFlickerWaitMin + GetRand(kFlickerWaitRange);
}

void ScreenNoise::Draw() const
{
	const int w = Game::kScreenWidth;
	const int h = Game::kScreenHeight;

	//‚´‚ç‚Â‚«
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kGrainAlpha);
	for (int i = 0; i < kGrainNum; ++i)
	{
		const int x = GetRand(w);
		const int y = GetRand(h);
		const int gray = GetRand(255);
		DrawBox(x, y, x + kGrainSize, y + kGrainSize, GetColor(gray, gray, gray), true);
	}

	//‘–¸ü
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kScanLineAlpha);
	for (int y = 0; y < h; y += kScanLineInterval)
	{
		DrawLine(0, y, w, y, Game::BlackColor());
	}

	//—¬‚ê‚é‘Ñ
	SetDrawBlendMode(DX_BLENDMODE_ADD, kBandAlpha);
	DrawBox(0, bandY_ - kBandHeight, w, bandY_, Game::WhiteColor(), true);

	//Žl‹÷‚ÌˆÃ‚³
	for (int i = 0; i < kVignetteSteps; ++i)
	{
		const int alpha = kVignetteMaxAlpha * (kVignetteSteps - i) / kVignetteSteps;
		const int in = i * kVignetteStepWidth;
		const int out = in + kVignetteStepWidth;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha / 2);
		DrawBox(in, in, w - in, out, Game::BlackColor(), true);
		DrawBox(in, h - out, w - in, h - in, Game::BlackColor(), true);
		DrawBox(in, out, out, h - out, Game::BlackColor(), true);
		DrawBox(w - out, out, w - in, h - out, Game::BlackColor(), true);
	}

	//‚¿‚ç‚Â‚«
	if (flickerFrame_ > 0)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, kFlickerAlpha);
		DrawBox(0, 0, w, h, Game::BlackColor(), true);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
