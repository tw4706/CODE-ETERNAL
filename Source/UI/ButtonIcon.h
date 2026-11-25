#pragma once
#include <string>
#include <vector>

/// <summary>
/// パッドのボタンの絵(data/UI/Button/White の画像)
/// </summary>
namespace ButtonIcon
{
	/// <summary>
	/// 見た目の種類(画像は1種類なので、画像が無いときの描き方だけが変わる)
	/// </summary>
	enum class Style
	{
		Outline,	//黒の半透明と白い縁(普段)
		Solid,		//白い本体と黒い文字(今押してほしいとき)
	};

	//ボタンの標準の高さと、操作説明の行で使う高さ
	constexpr int kDefaultHeight = 32;
	constexpr int kGuideHeight = 26;

	/// <summary>
	/// 操作説明の1組(ボタンと行動の名前)
	/// </summary>
	struct GuideItem
	{
		std::wstring button;
		std::wstring label;
	};

	/// <summary>
	/// ボタンの幅(LT+RTのようなものは並べた幅)
	/// </summary>
	/// <param name="button">ボタン(A/B/X/Y/LB/RB/LT/RT/LS/RS、十字キーの上下UD・左右LR。同時押しはLT+RT)</param>
	/// <param name="font">中の文字のフォント(画像が無いときと+に使う)</param>
	/// <param name="height">ボタンの高さ</param>
	int GetWidth(const std::wstring& button, int font, int height = kDefaultHeight);

	/// <summary>
	/// ボタンの描画
	/// </summary>
	/// <param name="left">左端</param>
	/// <param name="centerY">上下の中心</param>
	/// <param name="button">ボタン</param>
	/// <param name="alpha">濃さ(0から255)</param>
	/// <param name="font">中の文字のフォント(画像が無いときと+に使う)</param>
	/// <param name="fontSize">中の文字の大きさ</param>
	/// <param name="style">見た目の種類</param>
	/// <param name="height">ボタンの高さ</param>
	void Draw(int left, int centerY, const std::wstring& button, int alpha, int font, int fontSize,
		Style style = Style::Outline, int height = kDefaultHeight);

	/// <summary>
	/// 操作説明の行の幅
	/// </summary>
	int GetGuideWidth(const std::vector<GuideItem>& items, int buttonFont, int labelFont, int height = kGuideHeight);

	/// <summary>
	/// 操作説明の行(ボタン 名前　ボタン 名前…)を左から並べて描く
	/// </summary>
	/// <param name="left">左端</param>
	/// <param name="centerY">上下の中心</param>
	/// <param name="items">ボタンと名前の組</param>
	/// <param name="alpha">濃さ(0から255)</param>
	/// <param name="buttonFont">ボタンの中の文字のフォント</param>
	/// <param name="buttonFontSize">ボタンの中の文字の大きさ</param>
	/// <param name="labelFont">名前のフォント</param>
	/// <param name="labelColor">名前の色</param>
	/// <param name="height">ボタンの高さ</param>
	void DrawGuide(int left, int centerY, const std::vector<GuideItem>& items, int alpha,
		int buttonFont, int buttonFontSize, int labelFont, unsigned int labelColor, int height = kGuideHeight);
}
