#pragma once
#include <DxLib.h>
#include <algorithm>
#include <cwchar>
#include <string>

/// <summary>
/// •¶š‚ğ˜g‚Éû‚ß‚é‚½‚ß‚ÌŠÖ”
/// </summary>
namespace TextUtil
{
	//s‚Ì‚‚³‚ÉŠ|‚¯‚é”{—¦
	constexpr int kLineHeightRatePercent = 140;

	/// <summary>
	/// d‚È‚ç‚¸‚É•À‚×‚ç‚ê‚és‚Ì‚‚³
	/// </summary>
	inline int GetLineHeight(int font)
	{
		return GetFontLineSpaceToHandle(font) * kLineHeightRatePercent / 100;
	}

	/// <summary>
	/// •¶š‚Ì‰¡•
	/// </summary>
	inline int GetWidth(const wchar_t* text, int font)
	{
		return GetDrawStringWidthToHandle(text, static_cast<int>(wcslen(text)), font);
	}

	/// <summary>
	/// k‚ß‚½Œã‚Ì‰¡•
	/// </summary>
	inline int GetFitWidth(const wchar_t* text, int font, int maxWidth)
	{
		return (std::min)(GetWidth(text, font), maxWidth);
	}

	/// <summary>
	/// ‰¡•‚Éû‚Ü‚ç‚È‚¯‚ê‚Îk‚ß‚Ä•`‚­
	/// </summary>
	inline void DrawFit(int x, int y, const wchar_t* text, unsigned int color, int font, int maxWidth)
	{
		const int width = GetWidth(text, font);
		if (width <= maxWidth)
		{
			DrawStringToHandle(x, y, text, color, font);
			return;
		}
		const double rate = static_cast<double>(maxWidth) / width;
		DrawExtendStringToHandle(x, y, rate, rate, text, color, font);
	}

	/// <summary>
	/// ‰¡•‚ÅÜ‚è•Ô‚·(‹å“Ç“_‚Ís“ª‚É’u‚©‚È‚¢)
	/// </summary>
	inline std::wstring Wrap(const std::wstring& text, int font, int maxWidth)
	{
		std::wstring result;
		std::wstring line;
		for (wchar_t c : text)
		{
			if (c == L'\n')
			{
				result += line + L'\n';
				line.clear();
				continue;
			}

			const std::wstring next = line + c;
			const bool isPunctuation = (c == L'B' || c == L'A');
			if (!line.empty() && !isPunctuation && GetWidth(next.c_str(), font) > maxWidth)
			{
				result += line + L'\n';
				line = c;
				continue;
			}
			line = next;
		}
		return result + line;
	}
}
