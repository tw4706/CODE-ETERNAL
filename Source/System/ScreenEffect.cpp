#include "ScreenEffect.h"
#include "Game.h"
#include "GameTime.h"
#include <DxLib.h>
#include <algorithm>

namespace
{
	//ブラーで重ねる枚数
	constexpr int kBlurLayerNum = 5;

	//ブラー1枚ごとの拡大量
	constexpr float kBlurScaleStep = 0.025f;

	//ブラー1枚の濃さ
	constexpr int kBlurAlpha = 70;

	//赤の濃さ
	constexpr int kRedAlpha = 120;
}

void ScreenEffect::StartThrowEffect(float time)
{
	timer_ = time;
	duration_ = time;
}

void ScreenEffect::Draw()
{
	if (timer_ <= 0.0f) return;

	timer_ -= GameTime::GetDeltaTime();

	//だんだん弱める
	const float rate = std::clamp(timer_ / duration_, 0.0f, 1.0f);

	//シーンの切り替えなどで消えていたら作り直す
	int width = 0, height = 0;
	if (captureH_ == -1 || GetGraphSize(captureH_, &width, &height) == -1)
	{
		captureH_ = MakeGraph(Game::kScreenWidth, Game::kScreenHeight);
	}

	//今の画面を写し取り、中心から拡大しながら重ねて放射状のブラーにする
	GetDrawScreenGraph(0, 0, Game::kScreenWidth, Game::kScreenHeight, captureH_);
	const float centerX = Game::kScreenWidth * 0.5f;
	const float centerY = Game::kScreenHeight * 0.5f;
	for (int i = 1; i <= kBlurLayerNum; i++)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kBlurAlpha * rate));
		DrawRotaGraphF(centerX, centerY, 1.0 + kBlurScaleStep * i * rate, 0.0, captureH_, false);
	}

	//赤く染める
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kRedAlpha * rate));
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, GetColor(170, 20, 20), true);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
