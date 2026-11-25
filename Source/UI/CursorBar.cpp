#include "CursorBar.h"
#include <DxLib.h>
#include <algorithm>

namespace
{
	//帯の画像
	const wchar_t* const kGraphPath = L"data/UI/cursor.png";

	//目標へ寄る速さ
	constexpr float kFollowSpeed = 20.0f;

	//1フレームで進める時間の上限
	constexpr float kMaxDeltaTime = 0.1f;

	//マイクロ秒から秒へ
	constexpr float kMicroToSec = 1.0f / 1000000.0f;

	//加算の濃さ
	constexpr int kAddAlpha = 255;
}

CursorBar::CursorBar()
{
}

CursorBar::~CursorBar()
{
	if (handle_ != -1) DeleteGraph(handle_);
}

void CursorBar::Init()
{
	if (handle_ == -1)
	{
		handle_ = LoadGraph(kGraphPath);
		GetGraphSize(handle_, &graphWidth_, &graphHeight_);
	}
	Reset();
}

void CursorBar::Reset()
{
	hasTarget_ = false;
}

void CursorBar::SetTarget(float centerX, float centerY)
{
	targetX_ = centerX;
	targetY_ = centerY;

	//最初の1回はその位置に出す
	if (!hasTarget_)
	{
		posX_ = centerX;
		posY_ = centerY;
		hasTarget_ = true;
	}
}

void CursorBar::Update()
{
	//ポーズ中も動かすので実時間で進める
	const long long now = GetNowHiPerformanceCount();
	const float deltaTime = prevCount_ == 0 ? 0.0f : (std::min)((now - prevCount_) * kMicroToSec, kMaxDeltaTime);
	prevCount_ = now;

	const float rate = (std::min)(1.0f, deltaTime * kFollowSpeed);
	posX_ += (targetX_ - posX_) * rate;
	posY_ += (targetY_ - posY_) * rate;
}

void CursorBar::Draw() const
{
	if (handle_ == -1 || !hasTarget_) return;

	const float left = posX_ - graphWidth_ * 0.5f;
	const float top = posY_ - graphHeight_ * 0.5f;

	const int prevDrawMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	SetDrawBlendMode(DX_BLENDMODE_ADD, kAddAlpha);
	DrawGraphF(left, top, handle_, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetDrawMode(prevDrawMode);
}
