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
				DrawBox(centerX - half * (i + 1), top, centerX - half * i, top + height, color, TRUE);
				DrawBox(centerX + half * i, top, centerX + half * (i + 1), top + height, color, TRUE);
			}
			else
			{
				DrawBox(left + step * i, top, left + step * (i + 1), top + height, color, TRUE);
			}
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	/// <summary>
	/// 字間を空けた文字の幅
	/// </summary>
	inline int GetSpacedWidth(const wchar_t* text, int font, int spacing)
	{
		const int len = static_cast<int>(wcslen(text));
		if (len <= 0) return 0;
		return GetDrawStringWidthToHandle(text, len, font) + spacing * (len - 1);
	}

	/// <summary>
	/// 字間を空けて文字を描く(1文字ずつ並べる)
	/// </summary>
	inline void DrawSpacedString(int x, int y, const wchar_t* text, unsigned int color, int font, int spacing)
	{
		for (const wchar_t* p = text; *p != L'\0'; ++p)
		{
			DrawNStringToHandle(x, y, p, 1, color, font);
			x += GetDrawStringWidthToHandle(p, 1, font) + spacing;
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
			const int in = i * kStepWidth;
			const int out = in + kStepWidth;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha / 2);
			DrawBox(in, in, screenWidth - in, out, color, TRUE);
			DrawBox(in, screenHeight - out, screenWidth - in, screenHeight - in, color, TRUE);
			DrawBox(in, out, out, screenHeight - out, color, TRUE);
			DrawBox(screenWidth - out, out, screenWidth - in, screenHeight - out, color, TRUE);
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}
