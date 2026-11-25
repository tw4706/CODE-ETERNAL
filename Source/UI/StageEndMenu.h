#pragma once
#include "FontHandle.h"
#include "CursorBar.h"

class StageEndMenu
{
public:
	//終わり方
	enum class Type
	{
		Clear,
		GameOver,
	};

	//選んだ項目
	enum class Choice
	{
		None,			//まだ選んでいない
		Retry,			//リトライ
		StageSelect,	//ステージ選択
	};

	/// <summary>
	/// フォントを作る
	/// </summary>
	void Init();

	/// <summary>
	/// 表示を始める
	/// </summary>
	/// <param name="type">終わり方</param>
	/// <param name="hasMenu">項目を出すか</param>
	void Open(Type type, bool hasMenu);

	/// <summary>
	/// 表示を閉じる
	/// </summary>
	void Close();

	/// <summary>
	/// 時間を進め、カーソルを動かす
	/// </summary>
	/// <returns>決定した項目。決定していなければNone</returns>
	Choice Update(float deltaTime);

	void Draw() const;

	/// <summary>
	/// 表示中かどうか
	/// </summary>
	bool IsOpen() const { return isOpen_; }

	/// <summary>
	/// 表示を始めてからの時間
	/// </summary>
	float GetTime() const { return time_; }

private:
	//表示中かどうか
	bool isOpen_ = false;

	//項目を出すか
	bool hasMenu_ = true;

	//終わり方
	Type type_ = Type::Clear;

	//表示を始めてからの時間
	float time_ = 0.0f;

	//項目のカーソル
	int cursor_ = 0;

	//見出しと項目のフォント
	FontHandle titleFont_;
	FontHandle textFont_;

	//選んでいる項目のカーソル
	CursorBar cursorBar_;
};
