#pragma once
#include <DxLib.h>

/// <summary>
/// ゲームで使うフォント(data/Fontに同梱。どちらもSIL Open Font License)
/// </summary>
namespace GameFont
{
	//日本語を含む文字に使うフォント(しっぽり明朝)
	constexpr const wchar_t* kMain = L"Shippori Mincho";

	//英字と数字だけの見出しに使うフォント(Cinzel。日本語の文字は入っていない)
	constexpr const wchar_t* kLatin = L"Cinzel";

	//同梱しているフォントのファイル
	constexpr const wchar_t* kFontPaths[] =
	{
		L"data/Font/ShipporiMincho-Regular.ttf",
		L"data/Font/Cinzel-Regular.ttf",
		L"data/Font/Cinzel-Bold.ttf",
	};

	/// <summary>
	/// 同梱のフォントをこのアプリの中だけで使えるようにする(フォントを作る前に呼ぶ)
	/// </summary>
	inline void Load()
	{
		for (const wchar_t* path : kFontPaths)
		{
			AddFontResourceExW(path, FR_PRIVATE, nullptr);
		}
	}

	/// <summary>
	/// 同梱のフォントを手放す
	/// </summary>
	inline void Unload()
	{
		for (const wchar_t* path : kFontPaths)
		{
			RemoveFontResourceExW(path, FR_PRIVATE, nullptr);
		}
	}
}

/// <summary>
/// フォントハンドル(破棄時に自動で消す)
/// </summary>
class FontHandle
{
public:
	FontHandle() = default;
	~FontHandle() { Delete(); }

	FontHandle(const FontHandle&) = delete;
	FontHandle& operator=(const FontHandle&) = delete;

	/// <summary>
	/// フォントを作る(作成済みなら何もしない)
	/// </summary>
	/// <param name="size">文字の大きさ</param>
	/// <param name="thick">文字の太さ</param>
	/// <param name="fontName">フォント名(省略するとゲームの標準のフォント)</param>
	void Create(int size, int thick, const wchar_t* fontName = GameFont::kMain)
	{
		if (handle_ != -1) return;

		handle_ = CreateFontToHandle(fontName, size, thick, DX_FONTTYPE_ANTIALIASING_EDGE);
	}

	/// <summary>
	/// フォントを消す
	/// </summary>
	void Delete()
	{
		if (handle_ == -1) return;

		DeleteFontToHandle(handle_);
		handle_ = -1;
	}

	int Get() const { return handle_; }

private:
	int handle_ = -1;
};
