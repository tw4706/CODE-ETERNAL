#pragma once
#include "FontHandle.h"

/// <summary>
/// スコアアタックの制限時間
/// </summary>
class TimeLimit
{
public:
	TimeLimit();
	~TimeLimit();

	//コピーを禁止
	TimeLimit(const TimeLimit&) = delete;
	TimeLimit& operator=(const TimeLimit&) = delete;

	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="limitTime">制限時間</param>
	void Init(float limitTime);

	/// <summary>
	/// 残り時間を減らす
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	void Update(float deltaTime);

	/// <summary>
	/// 描画(画面の右上に残り時間を出す)
	/// </summary>
	void Draw() const;

	/// <summary>
	/// 残り時間を増やす(コンボのボーナスや時間増加アイテム用)
	/// </summary>
	/// <param name="seconds">増やす時間</param>
	void AddTime(float seconds);

	/// <summary>
	/// 時間切れかどうか
	/// </summary>
	bool IsTimeUp() const { return remainTime_ <= 0.0f; }

	/// <summary>
	/// 残り時間の取得
	/// </summary>
	float GetRemainTime() const { return remainTime_; }

	/// <summary>
	/// 残り時間を設定する(デバッグ用)
	/// </summary>
	/// <param name="seconds">残り時間</param>
	void SetRemainTime(float seconds) { remainTime_ = seconds < 0.0f ? 0.0f : seconds; }

private:
	//残り時間
	float remainTime_ = 0.0f;

	//フォントハンドル
	FontHandle fontHandle_;

	//増えた時間の表示のフォント
	FontHandle bonusFontHandle_;

	//表示中の増えた時間
	float bonusTime_ = 0.0f;

	//増えた時間を出す残り時間
	float bonusTimer_ = 0.0f;
};
