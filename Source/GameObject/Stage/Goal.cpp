#include "Goal.h"
#include "Stage.h"
#include "StageData.h"
#include "Enemy/EnemyBase.h"
#include "Game.h"
#include <DxLib.h>
#include <algorithm>
#include <cfloat>
#include <cmath>

namespace
{
	//目印を出す高さ(ゴールの床から)
	constexpr float kMarkerHeight = 250.0f;

	//これより近づいたら目印を消す距離と、消し始める距離
	constexpr float kMarkerHideDistance = 400.0f;
	constexpr float kMarkerFadeDistance = 800.0f;

	//画面の端に寄せるときの、端からの余白
	constexpr float kMarkerEdgeMargin = 60.0f;

	//ひし形の半分の大きさと、ふちの太さ
	constexpr float kMarkerSize = 12.0f;
	constexpr float kMarkerOutline = 3.0f;

	//上下にゆらす幅と速さ
	constexpr float kMarkerBobHeight = 4.0f;
	constexpr float kMarkerBobSpeed = 3.0f;

	//画面の外にあるときの矢印の、ひし形からの距離と大きさ
	constexpr float kArrowOffset = 24.0f;
	constexpr float kArrowSize = 9.0f;

	//距離の文字の大きさと太さ、ひし形からの間
	constexpr int kMarkerFontSize = 18;
	constexpr int kMarkerFontThick = 3;
	constexpr int kMarkerLabelSpace = 6;

	//ワールドの1mの長さ
	constexpr float kUnitPerMeter = 100.0f;

	//画面の外にあるとき、カメラの真後ろとみなす左右のずれ
	constexpr float kBehindEpsilon = 0.001f;

	//目印の色(ゴールのパッドに合わせた金色)
	unsigned int MarkerColor() { return GetColor(240, 200, 80); }
}

void Goal::Init(const StageData& stageData, const Stage& stage)
{
	isEnabled_ = stageData.hasGoal;
	pos_ = stage.CellToWorld(stageData.goal.x, stageData.goal.y);
	radius_ = stageData.goalRadius * stage.GetCellSize();

	//目印の距離の文字
	if (isEnabled_) markerFont_.Create(kMarkerFontSize, kMarkerFontThick, GameFont::kLatin);
}

void Goal::AddGuard(const std::shared_ptr<EnemyBase>& pEnemy)
{
	//ゴールを守る敵の追加
	guards_.push_back(pEnemy);
}

bool Goal::IsReached(const Vector3& playerPos) const
{
	Vector3 goalDistance = playerPos - pos_;
	goalDistance.y = 0.0f;

	//ゴールが有効な場合のみtrueを返す
	if (isEnabled_)
	{
		return goalDistance.LengthSq() < radius_ * radius_;
	}
	return false;
}

bool Goal::IsGuarded() const
{
	for (const auto& pGuard : guards_)
	{
		//消えていない、かつ倒れていない敵が1体でもいれば守られている
		const auto pEnemy = pGuard.lock();
		if (pEnemy && !pEnemy->IsDying()) return true;
	}
	return false;
}

void Goal::Draw() const
{
#ifdef _DEBUG
	//ゴールの範囲(デバッグ用)
	if (isEnabled_)
	{
		DrawSphere3D(pos_.ToDxlibVector(), radius_, 8, 0x00ff00, 0x00ff00, false);
	}
#endif
}

void Goal::DrawMarker(const Vector3& playerPos) const
{
	if (!isEnabled_) return;

	//近づいたら消す(最後はゴールのパッドを見て入る)
	Vector3 toGoal = pos_ - playerPos;
	toGoal.y = 0.0f;
	const float distance = toGoal.Length();
	if (distance <= kMarkerHideDistance) return;
	const float alphaRate = std::clamp((distance - kMarkerHideDistance) / (kMarkerFadeDistance - kMarkerHideDistance), 0.0f, 1.0f);

	//目印の位置を、カメラから見た座標と画面の座標にする
	Vector3 markerPos = pos_;
	markerPos.y += kMarkerHeight;
	const VECTOR viewPos = VTransform(markerPos.ToDxlibVector(), GetCameraViewMatrix());
	const VECTOR screenPos = ConvWorldPosToScreenPos(markerPos.ToDxlibVector());

	//目印を置いてよい画面の範囲
	const float minX = kMarkerEdgeMargin;
	const float maxX = Game::kScreenWidth - kMarkerEdgeMargin;
	const float minY = kMarkerEdgeMargin;
	const float maxY = Game::kScreenHeight - kMarkerEdgeMargin;
	const float centerX = Game::kScreenWidth * 0.5f;
	const float centerY = Game::kScreenHeight * 0.5f;

	const bool isOnScreen = viewPos.z > 0.0f && screenPos.z > 0.0f && screenPos.z < 1.0f &&
		screenPos.x >= minX && screenPos.x <= maxX && screenPos.y >= minY && screenPos.y <= maxY;

	float x = screenPos.x;
	float y = screenPos.y;

	//画面の外にあるときの、画面の中心から見た向き
	float dirX = 0.0f;
	float dirY = 0.0f;
	if (!isOnScreen)
	{
		//カメラから見た左右と上下の向き(画面は下がプラスなので上下を反対にする)
		dirX = viewPos.x;
		dirY = -viewPos.y;

		//カメラの後ろにあるときは、上下ではなく左右だけで示す
		if (viewPos.z <= 0.0f)
		{
			dirY = 0.0f;
			if (std::fabs(dirX) < kBehindEpsilon) dirX = 1.0f;
		}

		const float length = std::sqrt(dirX * dirX + dirY * dirY);
		dirX /= length;
		dirY /= length;

		//画面の中心から、その向きで余白の枠にぶつかる所に置く
		const float scaleX = std::fabs(dirX) > 0.0f ? (maxX - centerX) / std::fabs(dirX) : FLT_MAX;
		const float scaleY = std::fabs(dirY) > 0.0f ? (maxY - centerY) / std::fabs(dirY) : FLT_MAX;
		const float scale = (std::min)(scaleX, scaleY);
		x = centerX + dirX * scale;
		y = centerY + dirY * scale;
	}

	//ゆっくり上下にゆらして目に留まるようにする
	y += std::sin(GetNowCount() / 1000.0f * kMarkerBobSpeed) * kMarkerBobHeight;

	const unsigned int color = MarkerColor();
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * alphaRate));

	//ふちの黒いひし形と、その上に金色のひし形
	const float outer = kMarkerSize + kMarkerOutline;
	DrawQuadrangleAA(x, y - outer, x + outer, y, x, y + outer, x - outer, y, Game::BlackColor(), true);
	DrawQuadrangleAA(x, y - kMarkerSize, x + kMarkerSize, y, x, y + kMarkerSize, x - kMarkerSize, y, color, true);

	//画面の外にあるときは、ゴールのある向きに矢印を出す
	if (!isOnScreen)
	{
		const float tipX = x + dirX * (kArrowOffset + kArrowSize);
		const float tipY = y + dirY * (kArrowOffset + kArrowSize);
		const float baseX = x + dirX * kArrowOffset;
		const float baseY = y + dirY * kArrowOffset;
		DrawTriangleAA(tipX, tipY, baseX - dirY * kArrowSize, baseY + dirX * kArrowSize,
			baseX + dirY * kArrowSize, baseY - dirX * kArrowSize, color, true);
	}

	//ひし形の下に、ゴールまでの距離をメートルで出す
	wchar_t label[16];
	swprintf_s(label, L"%dm", static_cast<int>(distance / kUnitPerMeter));
	const int font = markerFont_.Get();
	const int labelWidth = GetDrawStringWidthToHandle(label, static_cast<int>(wcslen(label)), font);
	DrawStringToHandle(static_cast<int>(x) - labelWidth / 2, static_cast<int>(y + outer) + kMarkerLabelSpace,
		label, color, font, Game::BlackColor());

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
