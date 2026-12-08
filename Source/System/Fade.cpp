#include "Fade.h"
#include "Game.h"
#include <DxLib.h>

namespace
{
	//フェードにかけるフレーム数
	constexpr int kFadeFrame = 30;
}

void Fade::StartFadeIn()
{
	state_ = State::FadeIn;
	frame_ = kFadeFrame;
}

void Fade::StartFadeOut()
{
	state_ = State::FadeOut;
	frame_ = 0;
}

void Fade::Update()
{
	if (state_ == State::FadeIn)
	{
		frame_--;
		if (frame_ <= 0)
		{
			frame_ = 0;
			state_ = State::None;
		}
	}
	else if (state_ == State::FadeOut)
	{
		frame_++;
		if (frame_ >= kFadeFrame)
		{
			frame_ = kFadeFrame;
			state_ = State::FadeOutEnd;
		}
	}
}

void Fade::Draw() const
{
	if (frame_ <= 0) return;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255 * frame_ / kFadeFrame);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
