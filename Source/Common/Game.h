#pragma once
#include<Dxlib.h>

// ゲーム全体で使用する定数
namespace Game
{
	// 画面情報
	constexpr int kScreenWidth = 1280;
	constexpr int kScreenHeight = 720;
	constexpr int kColorBitNum = 32;

	//半分が欲しい場合があるので追加した!(結構いいかも)
	constexpr float kHalf = 0.5f;

	//各色の取得
	//GetColorは画面のピクセル形式に依存するため、DxLib_Init後に呼ぶ必要がある
	//(定数にするとDxLib_Initより前に初期化されてしまうので関数にしている)
	inline unsigned int RedColor() { return GetColor(255, 0, 0); }
	inline unsigned int YellowColor() { return GetColor(255, 255, 0); }
	inline unsigned int BlackColor() { return GetColor(0, 0, 0); }
	inline unsigned int WhiteColor() { return GetColor(255, 255, 255); }
}
