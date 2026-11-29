#pragma once
#include "FontHandle.h"
class Score
{
public:
	Score();
	~Score();

	//コピーを禁止
	Score(const Score&) = delete;
	Score& operator=(const Score&) = delete;

	void Init();
	void Update(float deltaTime);
	void Draw()const;

	/// <summary>
	/// 敵を倒すとスコアを加算
	/// </summary>
	/// <param name="killPoint">キルポイント</param>
	bool AddKill(int killPoint);

	/// <summary>
	/// スコアの取得
	/// </summary>
	/// <returns></returns>
	int GetScore()const { return score_; }

	/// <summary>
	/// キル数の取得
	/// </summary>
	/// <returns></returns>
	int GetKillCount()const { return killCount_; }

	/// <summary>
	/// 最大コンボ数の取得
	/// </summary>
	/// <returns></returns>
	int GetMaxCombo()const { return maxComboCount_; }

private:

	//スコア
	int score_=0;

	//キル数
	int killCount_=0;

	//コンボ数
	int comboCount_=0;

	//最大コンボ数
	int maxComboCount_=0;

	//コンボの残り時間
	float comboTimer_=0.0f;

	//スコアのフォント
	FontHandle scoreFontHandle_;

	//キル数とコンボのフォント
	FontHandle infoFontHandle_;

	//コンボゲージの枠の画像
	int comboFrameHandle_ = -1;

	//コンボゲージの中身の画像
	int comboFillHandle_ = -1;

	//KILLとCOMBOの文字の画像
	int killHandle_ = -1;
	int comboHandle_ = -1;
};

