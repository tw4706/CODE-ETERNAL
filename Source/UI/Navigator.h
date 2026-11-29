#pragma once
#include "FontHandle.h"
#include "Vector3.h"
#include <string>
#include <vector>

/// <summary>
/// ナビゲーターの通信(画面下の字幕と声)
/// </summary>
class Navigator
{
public:
	/// <summary>
	/// セリフ1つ分
	/// </summary>
	struct Line
	{
		std::string trigger;		//きっかけ(Start=開始 Zone=範囲に入った それ以外はPlayEventで呼ぶ名前)
		Vector3 min;				//出す範囲の最小の角
		Vector3 max;				//出す範囲の最大の角
		float delay = 0.0f;			//きっかけから出すまでの時間(秒)
		std::wstring text;			//字幕(\nは改行にしてある)
		std::wstring voicePath;		//声のファイル(空なら字幕だけ)
	};

	~Navigator();

	/// <summary>
	/// フォントの作成
	/// </summary>
	void Init();

	/// <summary>
	/// セリフの設定と声の読み込み
	/// </summary>
	void SetLines(std::vector<Line> lines);

	/// <summary>
	/// 開始のセリフを予約する
	/// </summary>
	void Start();

	/// <summary>
	/// 名前で呼ぶセリフを、今出しているものを止めてすぐ出す(1回きり)
	/// </summary>
	/// <param name="trigger">CSVのTrigger</param>
	void PlayEvent(const std::string& trigger);

	/// <summary>
	/// 今のセリフを送る。文字送りの途中なら全文を出し、出し終わっていれば声を止めて次のセリフへ進む
	/// </summary>
	void Skip();

	/// <summary>
	/// 範囲のきっかけと字幕の更新
	/// </summary>
	void Update(const Vector3& playerPos, float deltaTime);

	/// <summary>
	/// 話している途中か(出す予定のセリフがあるときも含む)
	/// </summary>
	bool IsTalking() const;

	/// <summary>
	/// 字幕の描画
	/// </summary>
	void Draw() const;

private:
	/// <summary>
	/// 出す順番を待っているセリフ
	/// </summary>
	struct Pending
	{
		int index = -1;
		float timer = 0.0f;
	};

	/// <summary>
	/// セリフを出し始める
	/// </summary>
	void Begin(int index);

	/// <summary>
	/// 声と読み込んだ音の削除
	/// </summary>
	void Release();

	/// <summary>
	/// 声が鳴っているか
	/// </summary>
	bool IsVoicePlaying() const;

	std::vector<Line> lines_;

	//セリフごとの声のハンドル(-1なら無し)
	std::vector<int> voiceHandles_;

	//出したことがあるか
	std::vector<bool> isPlayed_;

	//きっかけから出すまで待っているセリフ
	std::vector<Pending> pendings_;

	//出す順番を待っているセリフ
	std::vector<int> queue_;

	//今出しているセリフ(-1なら無し)
	int current_ = -1;

	//出している字幕の文字数
	float typedNum_ = 0.0f;

	//文字が出終わって声も止まってからの時間
	float holdTimer_ = 0.0f;

	//出ている割合(0から1)
	float alpha_ = 0.0f;

	//消えていく途中か
	bool isClosing_ = false;

	FontHandle textFont_;
	FontHandle nameFont_;
};
