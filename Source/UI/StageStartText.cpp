#include "StageStartText.h"
#include "HorrorUi.h"
#include "Game.h"
#include "SoundManager.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include <cwchar>

namespace
{
	//出す文字
	const wchar_t* const kText = L"MISSION START";

	//フォントの大きさと太さ・字間
	constexpr int kFontSize = 64;
	constexpr int kFontThick = 5;
	constexpr int kSpacing = 10;

	//画面の真ん中から上にずらす量
	constexpr int kOffsetY = 60;

	//出てくる(大きいところから縮む)
	constexpr int kInFrame = 14;
	constexpr float kInScale = 1.6f;

	//止まって見せる
	constexpr int kHoldFrame = 45;

	//散る(1文字の時間・端の文字が遅れる量・飛ぶ距離・縦に散る割合・大きくなる量)
	constexpr int kScatterFrame = 28;
	constexpr int kScatterSpread = 12;
	constexpr float kScatterDistance = 260.0f;
	constexpr float kScatterRise = 0.35f;
	constexpr float kScatterScale = 0.8f;

	//後ろの帯(高さ・濃さ・幅)
	constexpr int kBandHeight = 96;
	constexpr int kBandAlpha = 150;
	constexpr int kBandWidth = 900;

	//散り始めるフレーム
	constexpr int kScatterStart = kInFrame + kHoldFrame;

	//消えるフレーム
	constexpr int kEndFrame = kScatterStart + kScatterSpread + kScatterFrame;

	const unsigned int kTextColor = GetColor(235, 235, 235);

	float EaseOut(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }
}

void StageStartText::Init()
{
	font_.Create(kFontSize, kFontThick, GameFont::kLatin);
}

void StageStartText::Start()
{
	frame_ = 0;
}

void StageStartText::Update()
{
	if (frame_ < 0) return;

	//出始めに鳴らす
	if (frame_ == 0) SoundManager::GetInstance().PlaySe(SoundManager::SeType::GameStart);

	frame_++;
	if (frame_ >= kEndFrame) frame_ = -1;
}

void StageStartText::Draw() const
{
	if (frame_ < 0) return;

	const int font = font_.Get();
	const int textWidth = HorrorUi::GetSpacedWidth(kText, font, kSpacing);
	const float halfWidth = textWidth * Game::kHalf;
	const float centerX = Game::kScreenWidth * Game::kHalf;
	const float centerY = Game::kScreenHeight * Game::kHalf - kOffsetY;

	//出てくるときの濃さと大きさ
	const float inRate = EaseOut((std::min)(static_cast<float>(frame_) / kInFrame, 1.0f));
	const float inScale = kInScale + (1.0f - kInScale) * inRate;

	//帯は散るのに合わせて消す
	const float bandRate = inRate * (1.0f - std::clamp(static_cast<float>(frame_ - kScatterStart) / kScatterFrame, 0.0f, 1.0f));
	if (bandRate > 0.0f)
	{
		HorrorUi::DrawFadeBand(static_cast<int>(centerX) - kBandWidth / 2, static_cast<int>(centerY) - kBandHeight / 2,
			kBandWidth, kBandHeight, Game::BlackColor(), static_cast<int>(kBandAlpha * bandRate), true);
	}

	//1文字ずつ置く
	const int textLength = static_cast<int>(wcslen(kText));
	float x = centerX - halfWidth;
	for (int i = 0; i < textLength; ++i)
	{
		const wchar_t ch[2] = { kText[i], L'\0' };
		const int charWidth = GetDrawStringWidthToHandle(ch, 1, font);
		const float charCenterX = x + charWidth * Game::kHalf;
		x += charWidth + kSpacing;
		if (ch[0] == L' ') continue;

		//真ん中からの横の位置(-1～1)
		const float side = (charCenterX - centerX) / halfWidth;

		//真ん中の文字から先に散る
		const int delay = static_cast<int>(std::abs(side) * kScatterSpread);
		const float scatterRate = std::clamp(static_cast<float>(frame_ - kScatterStart - delay) / kScatterFrame, 0.0f, 1.0f);
		const float move = EaseOut(scatterRate) * kScatterDistance;

		//外向きに飛ばす(縦は1文字ごとに上下を変える)
		const float dirY = (i % 2 == 0 ? -1.0f : 1.0f) * kScatterRise;
		const float drawCenterX = centerX + (charCenterX - centerX) * inScale + side * move;
		const float drawCenterY = centerY + dirY * move;
		const float scale = inScale + kScatterScale * scatterRate;
		const int alpha = static_cast<int>(255.0f * inRate * (1.0f - scatterRate));
		if (alpha <= 0) continue;

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawExtendStringToHandle(static_cast<int>(drawCenterX - charWidth * scale * Game::kHalf),
			static_cast<int>(drawCenterY - kFontSize * scale * Game::kHalf),
			scale, scale, ch, kTextColor, font);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
