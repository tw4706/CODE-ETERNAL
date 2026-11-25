#pragma once
#include "Input.h"
#include "SoundManager.h"

/// <summary>
/// 上下の入力でカーソルを動かす
/// </summary>
/// <param name="cursor">今のカーソル</param>
/// <param name="menuNum">項目の数</param>
/// <returns>動かした後のカーソル</returns>
inline int MoveMenuCursor(int cursor, int menuNum)
{
	const Input& input = Input::GetInstance();
	const int prev = cursor;

	if (input.IsTriggered("up"))
	{
		cursor = (cursor + menuNum - 1) % menuNum;
	}
	if (input.IsTriggered("down"))
	{
		cursor = (cursor + 1) % menuNum;
	}

	//動いたら移動音
	if (cursor != prev)
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::CursorMove);
	}
	return cursor;
}
