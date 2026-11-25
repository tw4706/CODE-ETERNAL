#pragma once
#include "FontHandle.h"

/// <summary>
/// 画面の上に出すお知らせ(変装を見破られた、など)
/// </summary>
class Notice
{
public:
	Notice();
	~Notice();

	//コピーを禁止
	Notice(const Notice&) = delete;
	Notice& operator=(const Notice&) = delete;

	/// <summary>
	/// フォントの作成
	/// </summary>
	void Init();

	/// <summary>
	/// 出しておく残り時間を減らす
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	void Update(float deltaTime);

	/// <summary>
	/// 描画
	/// </summary>
	void Draw() const;

	/// <summary>
	/// お知らせを出す
	/// </summary>
	/// <param name="text">出す文字</param>
	void Show(const wchar_t* text);

private:
	//出す文字
	const wchar_t* text_ = nullptr;

	//出しておく残り時間
	float timer_ = 0.0f;

	//フォント
	FontHandle fontHandle_;
};
