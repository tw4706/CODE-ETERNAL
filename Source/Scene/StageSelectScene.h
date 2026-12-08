#pragma once
#include "Scene.h"
#include "Fade.h"
#include "FontHandle.h"
#include "ScreenNoise.h"
#include "Stage/StageData.h"
#include <memory>
#include <string>
#include <vector>

class GameScene;

/// <summary>
/// ステージセレクト(作戦ファイル)
/// </summary>
class StageSelectScene :public Scene
{
	friend struct PlayBotAccess;	//TEMP playtest
public:
	StageSelectScene(SceneManager& sceneManager);
	~StageSelectScene();

	void Init()override;
	void Update()override;
	void Draw()override;

private:
	/// <summary>
	/// 画面の段階
	/// </summary>
	enum class Step
	{
		Select,		//選んでいる
		Briefing,	//暗転して作戦名とヒントを出し、裏で読み込んでいる
	};

	/// <summary>
	/// ヒント1つ分
	/// </summary>
	struct Tip
	{
		std::wstring title;
		std::wstring text;		//折り返し済み
		std::wstring button;	//操作のヒントならパッドのボタン(無ければ空)
	};

	//ステージセレクトメニューの項目
	enum class StageSelectMenuItem
	{
		Stealth,		//ステルス
		ScoreAttack,	//スコアアタック
		BossBattle		//ボス戦
	};

	/// <summary>
	/// 選んでいるときの更新
	/// </summary>
	void UpdateSelect();

	/// <summary>
	/// 作戦名の画面に入り、読み込みを始める
	/// </summary>
	void StartBriefing();

	/// <summary>
	/// 作戦名の画面の更新
	/// </summary>
	void UpdateBriefing();

	/// <summary>
	/// フォントを作る
	/// </summary>
	void CreateFonts();

	/// <summary>
	/// stages_から、写真と折り返した説明を作る
	/// </summary>
	void BuildStageViews();

	/// <summary>
	/// 選んだステージのヒントを読み込む
	/// </summary>
	void LoadTips();

	/// <summary>
	/// 左右でヒントのページを切り替える
	/// </summary>
	void UpdateTipPage();

	/// <summary>
	/// 右下にロードゲージ、準備ができたら開始のボタンを描く
	/// </summary>
	void DrawLoadStatus(int alpha) const;

	/// <summary>
	/// 開始のボタン(Aと作戦開始)を描く
	/// </summary>
	void DrawStartButton(int alpha) const;

	/// <summary>
	/// ヒントを描く
	/// </summary>
	void DrawTips(int alpha) const;

	/// <summary>
	/// 選んでいるステージの監視カメラの映像を描く
	/// </summary>
	void DrawFeed() const;

	/// <summary>
	/// カメラを切り替えた瞬間の砂嵐を描く
	/// </summary>
	void DrawCut() const;

	/// <summary>
	/// 右下の操作説明を描く
	/// </summary>
	void DrawSelectGuide() const;

	/// <summary>
	/// 右上のチャンネルの一覧を描く
	/// </summary>
	void DrawChannelList() const;

	/// <summary>
	/// 左下のステージの名前と説明を描く
	/// </summary>
	void DrawInfo() const;

	/// <summary>
	/// 決定後の狙いの枠を描く
	/// </summary>
	void DrawConnect() const;

	/// <summary>
	/// 暗転中の作戦名を描く
	/// </summary>
	void DrawBriefing() const;

	/// <summary>
	/// カーソルを変えて文字送りをやり直す
	/// </summary>
	void SetCursor(int cursor);

	/// <summary>
	/// カメラが首を振って次のチャンネルへ移る
	/// </summary>
	/// <param name="cursor">次のカーソル</param>
	/// <param name="dir">次の映像が入ってくる向き(1:右から -1:左から)</param>
	void ChangeChannel(int cursor, int dir);

	/// <summary>
	/// 映像の左上と大きさを求める
	/// </summary>
	/// <param name="offsetX">横にずらす量</param>
	/// <param name="scale">拡大率</param>
	void GetViewRect(float offsetX, float scale, float& left, float& top, float& width, float& height) const;

	/// <summary>
	/// 1つのステージの映像を描く(映像がなければ砂嵐)
	/// </summary>
	void DrawView(int index, float offsetX, float scale) const;

	/// <summary>
	/// "FILE 01"の形の番号
	/// </summary>
	std::wstring GetFileNumber(int index) const;

private:
	Step step_ = Step::Select;

	//一覧に出すステージ
	std::vector<StageInfo> stages_;

	//ステージごとの写真
	std::vector<int> thumbHandles_;

	//ステージごとの説明
	std::vector<std::wstring> descriptions_;

	//選んでいるカーソル
	int cursor_ = 0;

	//文字送りで出した文字数
	int typedNum_ = 0;

	//今の段階に入ってからのフレーム
	int frame_ = 0;

	//戻るを選んだか
	bool isBack_ = false;

	//裏で準備しているゲームシーン
	std::shared_ptr<GameScene> pGameScene_;

	//読み込みが終わり、次のフレームで組み立てるか
	bool isPreparing_ = false;

	//ヒント
	std::vector<Tip> tips_;
	int tipIndex_ = 0;

	//始めるボタンを押してからのフレーム
	int leaveFrame_ = -1;

	//準備ができたときのフレーム
	int readyFrame_ = -1;

	//ヒントの本文を文字送りで出した文字数
	int tipTypedNum_ = 0;

	//読み込み画面の背景
	int briefingBackHandle_ = -1;

	//映像の揺れに使う、ずっと増えるフレーム
	int viewFrame_ = 0;

	//カメラを切り替えた砂嵐の残りフレーム
	int cutFrame_ = 0;

	//決定してからのフレーム
	int connectFrame_ = -1;

	//首振りの前のカーソルと残りフレームと向き
	int prevCursor_ = 0;
	int panFrame_ = 0;
	int panDir_ = 1;

	Fade fade_;
	ScreenNoise noise_;
	FontHandle headFont_;
	FontHandle nameFont_;
	FontHandle textFont_;
	FontHandle smallFont_;
	FontHandle hudFont_;
	FontHandle labelFont_;
	FontHandle buttonFont_;
};
