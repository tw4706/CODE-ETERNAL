#pragma once
#include "FontHandle.h"
#include"Animation.h"
#include"Model.h"
#include <string>


class Result
{
public:
	//リザルトで選んだ項目
	enum class Choice
	{
		None,			//まだ選んでいない
		Retry,			//リトライ
		StageSelect,	//ステージ選択に戻る
	};

	//ランクの境目のスコア
	struct RankBorder
	{
		int s = 0;
		int a = 0;
		int b = 0;
	};

	Result();
	~Result();

	//コピーを禁止
	Result(const Result&) = delete;
	Result& operator=(const Result&) = delete;

	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="rankBorder">ランクの境目</param>
	void Init(const RankBorder& rankBorder);

	/// <summary>
	/// リザルトを開く
	/// </summary>
	/// <param name="isTimeUp">時間切れならtrue、死亡ならfalse</param>
	/// <param name="score">スコア</param>
	/// <param name="killCount">キル数</param>
	/// <param name="maxCombo">最大コンボ数</param>
	/// <param name="prevHighScore">今回の結果を保存する前の最高記録</param>
	void Open(bool isTimeUp, int score, int killCount, int maxCombo, int prevHighScore);

	/// <summary>
	/// カウントアップと項目の選択
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	/// <returns>決定した項目。決定していなければNone</returns>
	Choice Update(float deltaTime);

	void Draw();

	/// <summary>
	/// 開いているかどうか
	/// </summary>
	bool IsOpen() const { return isOpen_; }

	/// <summary>
	/// Sランクかどうか
	/// </summary>
	bool IsRankS() const { return score_ >= rankBorder_.s; }

private:
	//ランクの種類
	enum class Rank
	{
		S,
		A,
		B,
		C,
		None,
	};

	/// <summary>
	/// ランクの取得
	/// </summary>
	Rank GetRank() const;

	/// <summary>
	/// カウントアップ中の値
	/// </summary>
	/// <param name="target">最終的な値</param>
	/// <param name="startTime">数え始める時間</param>
	/// <param name="duration">数え終わるまでの時間</param>
	int GetCountUpValue(int target, float startTime, float duration) const;

	/// <summary>
	/// カウントアップが終わったかどうか
	/// </summary>
	bool IsCountUpFinished() const;

	/// <summary>
	/// 前のフレームから今までの間に来たタイミングの音を鳴らす
	/// </summary>
	/// <param name="prevTime">前のフレームの経過時間</param>
	/// <param name="isSkipped">決定ボタンで飛ばしたフレームならtrue</param>
	void PlayTimelineSe(float prevTime, bool isSkipped);

	/// <summary>
	/// 開いた最初の描画で今の画面を写し取り、ぼかしておく
	/// </summary>
	void CaptureBackground();

	/// <summary>
	/// 結果の表を描く
	/// </summary>
	void DrawTable() const;

	/// <summary>
	/// 右のランクを描く
	/// </summary>
	void DrawRank() const;


	/// <summary>
	/// 下の操作説明を描く
	/// </summary>
	void DrawGuide() const;

	/// <summary>
	/// プレイヤーのモデルを専用の画面に描き、左に貼る
	/// </summary>
	void DrawPlayerModel() const;

private:
	//ランクの境目
	RankBorder rankBorder_;

	//開いているかどうか
	bool isOpen_ = false;

	//時間切れで終わったかどうか
	bool isTimeUp_ = true;

	//結果
	int score_ = 0;
	int killCount_ = 0;
	int maxCombo_ = 0;
	int prevHighScore_ = 0;

	//開いてからの時間
	float elapsedTime_ = 0.0f;

	//ぼかした背景
	int backHandle_ = -1;
	bool isCaptured_ = false;

	//ランクの画像
	int rankHandles_[static_cast<int>(Rank::None)] = { -1, -1, -1, -1 };

	//見出し(RESULT)の画像
	int titleHandle_ = -1;

	//表のラベルの画像
	int labelHandles_[4] = { -1, -1, -1, -1 };

	//NEW RECORDの札の画像と、ランクの上のRANKの画像
	int newRecordHandle_ = -1;
	int rankLabelHandle_ = -1;

	//フォント
	FontHandle labelFontHandle_;
	FontHandle valueFontHandle_;
	FontHandle bigValueFontHandle_;
	FontHandle guideFontHandle_;

	//リザルト用プレイヤーのモデルとアニメーション
	Model resultPlayerModel_;
	Animation resultPlayerAnimation_;

	//プレイヤーのモデルを描く画面
	int modelScreen_ = -1;
};
