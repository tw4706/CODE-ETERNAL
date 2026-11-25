#include "NoDisguiseArea.h"
#include "StageData.h"
#include "Player/Player.h"
#include "Stage.h"
#include <algorithm>

namespace
{

	//デバッグ表示する変装できないエリアの高さ
	constexpr float kNoDisguiseAreaDebugHeight = 200.0f;
}

void NoDisguiseArea::Init(const StageData& stageData, const Stage& stage)
{
	//変装できないエリア
	hasNoDisguiseArea_ = stageData.hasNoDisguiseArea;
	if (hasNoDisguiseArea_)
	{
		const Vector3 corner1 = stage.CellToWorld(stageData.noDisguiseMin.x - 0.5f, stageData.noDisguiseMin.y - 0.5f);
		const Vector3 corner2 = stage.CellToWorld(stageData.noDisguiseMax.x + 0.5f, stageData.noDisguiseMax.y + 0.5f);
		noDisguiseMin_ = Vector3((std::min)(corner1.x, corner2.x), corner1.y, (std::min)(corner1.z, corner2.z));
		noDisguiseMax_ = Vector3((std::max)(corner1.x, corner2.x), corner1.y, (std::max)(corner1.z, corner2.z));
	}
}

void NoDisguiseArea::Update(Player& player)
{
	if (!hasNoDisguiseArea_) return;

	isDiscovered_ = false;

	//XとZが範囲に入っているかどうかを見る
	const Vector3& pos = player.GetPos();
	const bool isInside =
		pos.x >= noDisguiseMin_.x && pos.x <= noDisguiseMax_.x &&
		pos.z >= noDisguiseMin_.z && pos.z <= noDisguiseMax_.z;

	//エリアの中では変装ボタンを押しても変装しない
	player.SetDisguiseBlocked(isInside);

	//変装したまま入ってきたら見破られて解ける
	if (isInside && player.GetDisguise().IsDisguising())
	{
		player.CancelDisguise();
		isDiscovered_ = true;
	}
}

void NoDisguiseArea::Draw() const
{
#ifdef _DEBUG
	//変装できないエリアの範囲
	if (hasNoDisguiseArea_)
	{
		const Vector3 top(noDisguiseMax_.x, noDisguiseMax_.y + kNoDisguiseAreaDebugHeight, noDisguiseMax_.z);
		DrawCube3D(noDisguiseMin_.ToDxlibVector(), top.ToDxlibVector(), 0xff4040, 0xff4040, false);
	}
#endif
}
