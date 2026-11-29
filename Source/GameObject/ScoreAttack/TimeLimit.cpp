#include "TimeLimit.h"
#include "Game.h"
#include "SoundManager.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>

namespace
{
	//フォントの大きさと太さ
	constexpr int kFontSize = 56;
	constexpr int kFontThick = 3;

	//画面の上からの位置(横は中央)
	constexpr int kDrawY = 24;

	//増えた時間の表示
	constexpr int kBonusFontSize = 30;
	constexpr float kBonusShowTime = 1.5f;
	constexpr float kBonusFadeTime = 0.4f;
	constexpr int kBonusSpace = 16;
	constexpr float kBonusRise = 12.0f;

	//残りがこの秒数以下になったら赤く表示する
	constexpr float kWarningTime = 10.0f;

	//1分の秒数
	constexpr int kSecondsPerMinute = 60;
}

TimeLimit::TimeLimit()
{
}

TimeLimit::~TimeLimit()
{
}

void TimeLimit::Init(float limitTime)
{
	remainTime_ = limitTime;

	//フォントは最初の1回だけ作る
	fontHandle_.Create(kFontSize, kFontThick, GameFont::kLatin);
	bonusFontHandle_.Create(kBonusFontSize, kFontThick, GameFont::kLatin);

	bonusTime_ = 0.0f;
	bonusTimer_ = 0.0f;
}

void TimeLimit::Update(float deltaTime)
{
	const float prevTime = remainTime_;
	remainTime_ = (std::max)(remainTime_ - deltaTime, 0.0f);

	//赤くなる秒数を切った瞬間に鳴らす
	if (prevTime > kWarningTime && remainTime_ <= kWarningTime)
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::TimeAlert);
	}
	bonusTimer_ = (std::max)(bonusTimer_ - deltaTime, 0.0f);
}

void TimeLimit::Draw() const
{
	//秒の途中は切り上げる(始まった瞬間は2:00、0:00になるのは時間切れのときだけ)
	const int totalSeconds = static_cast<int>(std::ceil(remainTime_));
	const int minutes = totalSeconds / kSecondsPerMinute;
	const int seconds = totalSeconds % kSecondsPerMinute;

	const unsigned int color = remainTime_ <= kWarningTime ? Game::RedColor() : Game::WhiteColor();

	//文字の幅から、画面の中央に来る位置を求める
	const int width = GetDrawFormatStringWidthToHandle(fontHandle_.Get(), L"%d:%02d", minutes, seconds);
	const int x = (Game::kScreenWidth - width) / 2;

	DrawFormatStringToHandle(x, kDrawY, color, fontHandle_.Get(), L"%d:%02d", minutes, seconds);

	//増えた時間を残り時間の右に出し、少し上がりながら消す
	if (bonusTimer_ <= 0.0f) return;

	const int bonus = static_cast<int>(std::round(bonusTime_));
	const int bonusX = x + width + kBonusSpace;
	const float elapsed = kBonusShowTime - bonusTimer_;
	const int bonusY = kDrawY + (kFontSize - kBonusFontSize) / 2 - static_cast<int>(kBonusRise * elapsed / kBonusShowTime);
	const float alpha = (std::min)(bonusTimer_ / kBonusFadeTime, 1.0f);

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(alpha * 255.0f));
	DrawFormatStringToHandle(bonusX, bonusY, GetColor(110, 220, 120), bonusFontHandle_.Get(), L"+%d", bonus);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TimeLimit::AddTime(float seconds)
{
	remainTime_ += seconds;

	//続けて増えたら足して出す
	bonusTime_ = bonusTimer_ > 0.0f ? bonusTime_ + seconds : seconds;
	bonusTimer_ = kBonusShowTime;
}
