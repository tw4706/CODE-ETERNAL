#include "Notice.h"
#include "Game.h"
#include <DxLib.h>
#include <algorithm>

namespace
{
	//フォントの大きさと太さ
	constexpr int kFontSize = 28;
	constexpr int kFontThick = 3;

	//出しておく時間
	constexpr float kShowTime = 2.5f;

	//フェードして消える時間
	constexpr float kFadeTime = 0.5f;

	//画面の上からの位置
	constexpr int kPosY = 150;
}

Notice::Notice()
{
}

Notice::~Notice()
{
}

void Notice::Init()
{
	fontHandle_.Create(kFontSize, kFontThick);
}

void Notice::Update(float deltaTime)
{
	timer_ = (std::max)(timer_ - deltaTime, 0.0f);
}

void Notice::Draw() const
{
	if (!text_ || timer_ <= 0.0f) return;

	//最後の少しでフェードして消す
	const float alpha = (std::min)(timer_ / kFadeTime, 1.0f);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(alpha * 255.0f));

	//画面の上の真ん中に出す
	const int width = GetDrawStringWidthToHandle(text_, static_cast<int>(wcslen(text_)), fontHandle_.Get());
	DrawStringToHandle((Game::kScreenWidth - width) / 2, kPosY, text_, GetColor(255, 80, 80), fontHandle_.Get());

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void Notice::Show(const wchar_t* text)
{
	text_ = text;
	timer_ = kShowTime;
}
