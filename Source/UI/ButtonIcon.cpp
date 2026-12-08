#include "ButtonIcon.h"
#include "Game.h"
#include <DxLib.h>
#include <cwctype>
#include <unordered_map>

namespace
{
	//ボタン画像(白い本体に黒い文字)。ファイル名は小文字のボタン名＋_l、上下左右に1pxの余白
	const wchar_t* const kImagePath = L"data/UI/Button/White/btn_";
	const wchar_t* const kImageSuffix = L"_l.png";
	constexpr int kImageMargin = 1;

	//画像が無いときに描く丸の頂点数と、四角の左右の余白・角の丸さの割合
	constexpr int kCircleVertexNum = 32;
	constexpr int kRectPadding = 8;
	constexpr float kRectRoundRate = 0.3f;

	//LT+RTの+の左右の余白
	constexpr int kPlusSpace = 6;

	//操作説明の、ボタンと名前の間と、組と組の間
	constexpr int kGuideLabelSpace = 8;
	constexpr int kGuideItemSpace = 28;

	unsigned int White() { return GetColor(240, 240, 240); }
	unsigned int Black() { return GetColor(16, 16, 16); }

	/// <summary>
	/// +で分ける(LT+RTならLTとRT)
	/// </summary>
	std::vector<std::wstring> SplitPlus(const std::wstring& text)
	{
		std::vector<std::wstring> parts;
		size_t start = 0;
		while (true)
		{
			const size_t end = text.find(L'+', start);
			parts.push_back(text.substr(start, end - start));
			if (end == std::wstring::npos) break;
			start = end + 1;
		}
		return parts;
	}

	/// <summary>
	/// 丸いボタンか(A/B/X/Yとスティック)
	/// </summary>
	bool IsRoundButton(const std::wstring& part)
	{
		return part.size() == 1 || part == L"LS" || part == L"RS";
	}

	/// <summary>
	/// 文字の幅
	/// </summary>
	int TextWidth(const std::wstring& text, int font)
	{
		return GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), font);
	}

	/// <summary>
	/// ボタン画像のハンドル(ボタンごとに最初の1回だけ読み込む。無ければ-1)
	/// </summary>
	int ImageHandle(const std::wstring& part)
	{
		static std::unordered_map<std::wstring, int> handles;
		const auto it = handles.find(part);
		if (it != handles.end()) return it->second;

		std::wstring name = part;
		for (wchar_t& c : name) c = static_cast<wchar_t>(towlower(c));
		const int handle = LoadGraph((kImagePath + name + kImageSuffix).c_str());
		handles[part] = handle;
		return handle;
	}

	/// <summary>
	/// 画像の本体(余白を除いた所)の高さ
	/// </summary>
	int ImageBodyHeight(int handle)
	{
		int graphWidth = 0;
		int graphHeight = 0;
		GetGraphSize(handle, &graphWidth, &graphHeight);
		return graphHeight - kImageMargin * 2;
	}

	/// <summary>
	/// 画面上のボタンの幅(画像があれば画像の比率、無ければ文字に合わせる)
	/// </summary>
	int PartWidth(const std::wstring& part, int font, int height)
	{
		const int handle = ImageHandle(part);
		if (handle != -1)
		{
			int graphWidth = 0;
			int graphHeight = 0;
			GetGraphSize(handle, &graphWidth, &graphHeight);
			return (graphWidth - kImageMargin * 2) * height / ImageBodyHeight(handle);
		}
		return IsRoundButton(part) ? height : TextWidth(part, font) + kRectPadding * 2;
	}

	/// <summary>
	/// 画像が無いときに、丸か角の丸い四角を描く
	/// </summary>
	void DrawFallback(int x, int centerY, int width, int height, const std::wstring& part, int font, int fontSize, ButtonIcon::Style style)
	{
		const bool isSolid = (style == ButtonIcon::Style::Solid);
		const unsigned int body = isSolid ? White() : Black();
		const unsigned int ink = isSolid ? Black() : White();
		const float half = height * 0.5f;
		if (IsRoundButton(part))
		{
			const float cx = x + half;
			DrawCircleAA(cx, static_cast<float>(centerY), half, kCircleVertexNum, body, true);
			if (!isSolid) DrawCircleAA(cx, static_cast<float>(centerY), half - 1.0f, kCircleVertexNum, ink, false, 2.0f);
		}
		else
		{
			const int round = static_cast<int>(height * kRectRoundRate);
			const int top = centerY - static_cast<int>(half);
			DrawRoundRect(x, top, x + width, top + height, round, round, body, true);
			if (!isSolid) DrawRoundRect(x, top, x + width, top + height, round, round, ink, false);
		}
		DrawStringToHandle(x + (width - TextWidth(part, font)) / 2, centerY - fontSize / 2, part.c_str(), ink, font);
	}
}

int ButtonIcon::GetWidth(const std::wstring& button, int font, int height)
{
	const std::vector<std::wstring> parts = SplitPlus(button);
	int width = 0;
	for (size_t i = 0; i < parts.size(); ++i)
	{
		if (i > 0) width += kPlusSpace * 2 + TextWidth(L"+", font);
		width += PartWidth(parts[i], font, height);
	}
	return width;
}

void ButtonIcon::Draw(int left, int centerY, const std::wstring& button, int alpha, int font, int fontSize, Style style, int height)
{
	const std::vector<std::wstring> parts = SplitPlus(button);
	int x = left;
	for (size_t i = 0; i < parts.size(); ++i)
	{
		//LT+RTの+
		if (i > 0)
		{
			x += kPlusSpace;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
			DrawStringToHandle(x, centerY - fontSize / 2, L"+", Game::WhiteColor(), font);
			x += TextWidth(L"+", font) + kPlusSpace;
		}

		const std::wstring& part = parts[i];
		const int width = PartWidth(part, font, height);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

		//画像があれば余白の分だけ外側に広げて描く
		const int handle = ImageHandle(part);
		if (handle != -1)
		{
			const float margin = static_cast<float>(kImageMargin * height) / ImageBodyHeight(handle);
			const float top = centerY - height * 0.5f;
			SetDrawMode(DX_DRAWMODE_BILINEAR);
			DrawExtendGraphF(x - margin, top - margin, x + width + margin, top + height + margin, handle, true);
			SetDrawMode(DX_DRAWMODE_NEAREST);
		}
		else
		{
			DrawFallback(x, centerY, width, height, part, font, fontSize, style);
		}
		x += width;
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

int ButtonIcon::GetGuideWidth(const std::vector<GuideItem>& items, int buttonFont, int labelFont, int height)
{
	int width = 0;
	for (size_t i = 0; i < items.size(); ++i)
	{
		if (i > 0) width += kGuideItemSpace;
		width += GetWidth(items[i].button, buttonFont, height) + kGuideLabelSpace + TextWidth(items[i].label, labelFont);
	}
	return width;
}

void ButtonIcon::DrawGuide(int left, int centerY, const std::vector<GuideItem>& items, int alpha,
	int buttonFont, int buttonFontSize, int labelFont, unsigned int labelColor, int height)
{
	const int labelTop = centerY - GetFontSizeToHandle(labelFont) / 2;
	int x = left;
	for (const GuideItem& item : items)
	{
		Draw(x, centerY, item.button, alpha, buttonFont, buttonFontSize, Style::Outline, height);
		x += GetWidth(item.button, buttonFont, height) + kGuideLabelSpace;

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawStringToHandle(x, labelTop, item.label.c_str(), labelColor, labelFont);
		x += TextWidth(item.label, labelFont) + kGuideItemSpace;
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
