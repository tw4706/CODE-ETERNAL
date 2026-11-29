#include "Score.h"
#include "GameTime.h"
#include "Game.h"
#include "LabelImage.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>

namespace
{
	//コンボの継続時間
	constexpr float kComboTime = 12.0f;

	//フォントの大きさと太さ
	constexpr int kScoreFontSize = 40;
	constexpr int kInfoFontSize = 24;
	constexpr int kFontThick = 3;

	//スコアの位置(上中央の残り時間の下)
	constexpr int kScoreY = 32;

	//キル数の位置
	constexpr int kKillY = 80;

	//コンボの位置
	constexpr int kComboY = 92;

	//コンボの残り時間のゲージ
	constexpr int kComboGaugeWidth = 160;
	constexpr int kComboGaugeHeight = 20;
	constexpr int kComboGaugeOffsetY = 30;

	//コンボゲージの画像
	const wchar_t* const kComboFramePath = L"data/UI/HPBar.png";
	const wchar_t* const kComboFillPath = L"data/UI/PlayerHP.png";

	//KILLとCOMBOの文字の画像と、表示する高さ
	const wchar_t* const kKillImagePath = L"data/UI/kill.png";
	const wchar_t* const kComboImagePath = L"data/UI/combo.png";
	constexpr int kInfoImageHeight = 22;

	//数字と文字の画像の間
	constexpr int kInfoImageGap = 8;

	//余白
	constexpr int kMargin = 40;
}

Score::Score()
{
}

Score::~Score()
{
	if (comboFrameHandle_ != -1) DeleteGraph(comboFrameHandle_);
	if (comboFillHandle_ != -1) DeleteGraph(comboFillHandle_);
	if (killHandle_ != -1) DeleteGraph(killHandle_);
	if (comboHandle_ != -1) DeleteGraph(comboHandle_);
}


void Score::Init()
{
	//フォントは最初の1回だけ作る
	scoreFontHandle_.Create(kScoreFontSize, kFontThick, GameFont::kLatin);
	infoFontHandle_.Create(kInfoFontSize, kFontThick, GameFont::kLatin);
	if (comboFrameHandle_ == -1) comboFrameHandle_ = LoadGraph(kComboFramePath);
	if (comboFillHandle_ == -1) comboFillHandle_ = LoadGraph(kComboFillPath);
	if (killHandle_ == -1) killHandle_ = LabelImage::Load(kKillImagePath, kInfoImageHeight);
	if (comboHandle_ == -1) comboHandle_ = LabelImage::Load(kComboImagePath, kInfoImageHeight);
}
void Score::Update(float deltaTime)
{
	comboTimer_ = (std::max)(comboTimer_ - deltaTime, 0.0f);

	if (comboTimer_ <= 0.0f)
	{
		comboCount_ = 0;
	}
}
void Score::Draw()const
{
	const int centerX = Game::kScreenWidth / 2;

	//スコア
	const int scoreWidth = GetDrawFormatStringWidthToHandle(scoreFontHandle_.Get(), L"SCORE %d", score_);
	DrawFormatStringToHandle(Game::kScreenWidth - kMargin - scoreWidth, kScoreY, Game::WhiteColor(), scoreFontHandle_.Get(), L"SCORE %d", score_);

	//キル数(右端に数字、その左にKILLの画像。画像が無ければ文字で出す)
	const int infoMiddle = kInfoFontSize / 2;
	if (killHandle_ != -1)
	{
		int imageW = 0;
		int imageH = 0;
		LabelImage::GetSize(killHandle_, &imageW, &imageH);
		const int numberWidth = GetDrawFormatStringWidthToHandle(infoFontHandle_.Get(), L"%d", killCount_);
		const int numberX = Game::kScreenWidth - kMargin - numberWidth;
		DrawFormatStringToHandle(numberX, kKillY, Game::WhiteColor(), infoFontHandle_.Get(), L"%d", killCount_);
		DrawGraph(numberX - kInfoImageGap - imageW, kKillY + infoMiddle - imageH / 2, killHandle_, TRUE);
	}
	else
	{
		const int killWidth = GetDrawFormatStringWidthToHandle(infoFontHandle_.Get(), L"KILL %d", killCount_);
		DrawFormatStringToHandle(Game::kScreenWidth - kMargin - killWidth, kKillY, Game::WhiteColor(), infoFontHandle_.Get(), L"KILL %d", killCount_);
	}

	//コンボ中だけコンボ数と残り時間を出す
	if (comboCount_ <= 0) return;

	//数字とCOMBOの画像を並べて真ん中にそろえる。画像は数字と同じ黄色に染める
	if (comboHandle_ != -1)
	{
		int imageW = 0;
		int imageH = 0;
		LabelImage::GetSize(comboHandle_, &imageW, &imageH);
		const int numberWidth = GetDrawFormatStringWidthToHandle(infoFontHandle_.Get(), L"%d", comboCount_);
		const int left = centerX - (numberWidth + kInfoImageGap + imageW) / 2;
		DrawFormatStringToHandle(left, kComboY, Game::YellowColor(), infoFontHandle_.Get(), L"%d", comboCount_);

		int r = 0, g = 0, b = 0;
		GetColor2(Game::YellowColor(), &r, &g, &b);
		SetDrawBright(r, g, b);
		DrawGraph(left + numberWidth + kInfoImageGap, kComboY + infoMiddle - imageH / 2, comboHandle_, TRUE);
		SetDrawBright(255, 255, 255);
	}
	else
	{
		const int comboWidth = GetDrawFormatStringWidthToHandle(infoFontHandle_.Get(), L"%d COMBO", comboCount_);
		DrawFormatStringToHandle(centerX - comboWidth / 2, kComboY, Game::YellowColor(), infoFontHandle_.Get(), L"%d COMBO", comboCount_);
	}

	//残り時間のゲージ
	const int gaugeTop = kComboY + kComboGaugeOffsetY;
	const int gaugeLeft = centerX - kComboGaugeWidth / 2;
	const int gaugeBottom = gaugeTop + kComboGaugeHeight;
	const float rate = std::clamp(comboTimer_ / kComboTime, 0.0f, 1.0f);

	//枠
	DrawExtendGraph(gaugeLeft, gaugeTop, gaugeLeft + kComboGaugeWidth, gaugeBottom, comboFrameHandle_, TRUE);

	//中身は残りの割合だけ左から切り出す
	int fillGraphWidth = 0;
	int fillGraphHeight = 0;
	GetGraphSize(comboFillHandle_, &fillGraphWidth, &fillGraphHeight);
	const int srcWidth = static_cast<int>(fillGraphWidth * rate);
	const int drawWidth = static_cast<int>(kComboGaugeWidth * rate);
	if (srcWidth <= 0 || drawWidth <= 0) return;
	DrawRectExtendGraph(gaugeLeft, gaugeTop, gaugeLeft + drawWidth, gaugeBottom,
		0, 0, srcWidth, fillGraphHeight, comboFillHandle_, TRUE);
}

bool Score::AddKill(int killPoint)
{

	if (comboTimer_ > 0.0f)
	{
		comboCount_++;
	}

	//倍率
	//上限をなんとなく2倍に設定(後々倍率を減らしたり増やしたりする余地はあり)
	float rate = (std::min)(1.0f + 0.1f * comboCount_, 2.0f);

	//スコアに適用
	score_ += static_cast<int>(killPoint * rate);

	//キルカウントの更新
	killCount_++;

	//最大コンボ数の更新
	maxComboCount_ = (std::max)(maxComboCount_, comboCount_);

	comboTimer_ = kComboTime;

	//コンボが5の倍数になったら時間を増加させる
	if (comboCount_ > 0 && comboCount_ % 5 == 0)
	{
		return true;
	}

	return false;
}
