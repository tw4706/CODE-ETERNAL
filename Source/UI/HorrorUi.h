#pragma once
#include <DxLib.h>
#include <cwchar>

/// <summary>
/// サバイバルホラー風のUIで共通して使う描画(端が消える帯・字間を空けた文字・赤い縁)
/// </summary>
namespace HorrorUi
{
	//帯を何本に分けて薄くするか
	constexpr int kFadeDivNum = 24;

	/// <summary>
	/// 端に向かって消えていく横長の帯
	/// </summary>
	/// <param name="left">左端</param>
	/// <param name="top">上端</param>
	/// <param name="width">幅</param>
	/// <param name="height">高さ</param>
	/// <param name="color">色</param>
	/// <param name="maxAlpha">一番濃いところの濃さ(0～255)</param>
	/// <param name="isFromCenter">trueなら中央が濃く左右に消える、falseなら左が濃く右に消える</param>
	inline void DrawFadeBand(int left, int top, int width, int height, unsigned int color, int maxAlpha, bool isFromCenter)
	{
		const int step = width / kFadeDivNum + 1;
		for (int i = 0; i < kFadeDivNum; ++i)
		{
			//2乗で消えるので、端がふわっとぼける
			const float rate = 1.0f - static_cast<float>(i) / kFadeDivNum;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(maxAlpha * rate * rate));

			if (isFromCenter)
			{
				const int centerX = left + width / 2;
				const int half = step / 2 + 1;
				DrawBox(centerX - half * (i + 1), top, centerX - half * i, top + height, color, true);
				DrawBox(centerX + half * i, top, centerX + half * (i + 1), top + height, color, true);
			}
			else
			{
				DrawBox(left + step * i, top, left + step * (i + 1), top + height, color, true);
			}
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	/// <summary>
	/// 字間を空けた文字の幅
	/// </summary>
	inline int GetSpacedWidth(const wchar_t* text, int font, int spacing)
	{
		const int textLength = static_cast<int>(wcslen(text));
		if (textLength <= 0) return 0;
		return GetDrawStringWidthToHandle(text, textLength, font) + spacing * (textLength - 1);
	}

	/// <summary>
	/// 字間を空けて文字を描く(1文字ずつ並べる)
	/// </summary>
	inline void DrawSpacedString(int x, int y, const wchar_t* text, unsigned int color, int font, int spacing)
	{
		for (const wchar_t* pChar = text; *pChar != L'\0'; ++pChar)
		{
			DrawNStringToHandle(x, y, pChar, 1, color, font);
			x += GetDrawStringWidthToHandle(pChar, 1, font) + spacing;
		}
	}

	/// <summary>
	/// 画面の縁を赤くにじませる(瀕死のときなど)
	/// </summary>
	/// <param name="maxAlpha">一番外側の濃さ(0～255)</param>
	inline void DrawRedEdge(int screenWidth, int screenHeight, int maxAlpha)
	{
		constexpr int kSteps = 16;
		constexpr int kStepWidth = 10;
		const unsigned int color = GetColor(120, 0, 0);
		for (int i = 0; i < kSteps; ++i)
		{
			const int alpha = maxAlpha * (kSteps - i) / kSteps;
			const int inner = i * kStepWidth;
			const int outer = inner + kStepWidth;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha / 2);
			DrawBox(inner, inner, screenWidth - inner, outer, color, true);
			DrawBox(inner, screenHeight - outer, screenWidth - inner, screenHeight - inner, color, true);
			DrawBox(inner, outer, outer, screenHeight - outer, color, true);
			DrawBox(screenWidth - outer, outer, screenWidth - inner, screenHeight - outer, color, true);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}
