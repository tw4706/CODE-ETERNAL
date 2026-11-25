#pragma once
#include "FontHandle.h"

/// <summary>
/// ステージの始めに出す「MISSION START」(真ん中の文字から外へ散って消える)
/// </summary>
class StageStartText
{
public:
	/// <summary>
	/// フォントの作成
	/// </summary>
	void Init();

	/// <summary>
	/// 出し始める
	/// </summary>
	void Start();

	/// <summary>
	/// 進める
	/// </summary>
	void Update();

	/// <summary>
	/// 描画
	/// </summary>
	void Draw() const;

private:
	//出し始めてからのフレーム(出していないなら-1)
	int frame_ = -1;

	//フォント
	FontHandle font_;
};
