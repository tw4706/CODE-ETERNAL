#pragma once
#include "Scene.h"
#include "Fade.h"
#include "FontHandle.h"
#include "ScreenNoise.h"
#include "CursorBar.h"
#include "Vector3.h"
#include "Stage/StageData.h"
#include <memory>
#include <string>
#include <vector>

class Stage;
class GameScene;

/// <summary>
/// タイトル画面
/// </summary>
class TitleScene :public Scene
{
	friend struct PlayBotAccess;	//TEMP playtest
public:
	TitleScene(SceneManager& sceneManager);
	~TitleScene();

	void Init()override;
	void Update()override;
	void Draw()override;

private:

	//タイトル画面の状態ごとの更新
	void IntroUpdate();
	void PressUpdate();
	void MenuUpdate();
	void CreditUpdate();
	void ConnectUpdate();

	/// <summary>
	/// 初めて遊ぶときに、映しているステージへカメラから入る準備を始める
	/// </summary>
	/// <returns>始めたらtrue</returns>
	bool StartConnect();

	//更新関数の関数ポインタ
	using UpdateFunc_t = void (TitleScene::*)();
	UpdateFunc_t update_;

	//----- ここから下は見た目(演出と描画) -----

	/// <summary>
	/// フォントを作る
	/// </summary>
	void CreateFonts();

	/// <summary>
	/// 演出の更新。状態に関係なく毎フレーム呼ぶ
	/// </summary>
	void UpdateEffect();

	/// <summary>
	/// ロゴ・赤い線・サブタイトルを描く
	/// </summary>
	void DrawLogo() const;

	/// <summary>
	/// ボタン待ちの文字を描く
	/// </summary>
	void DrawPress() const;

	/// <summary>
	/// メニューを描く
	/// </summary>
	void DrawMenu() const;

	/// <summary>
	/// 画面下の操作説明を描く
	/// </summary>
	void DrawGuide() const;

	/// <summary>
	/// クレジットを描く
	/// </summary>
	void DrawCredit() const;
	void DrawConnect() const;

	/// <summary>
	/// クレジットのCSVを読み込む
	/// </summary>
	void LoadCredits();

	/// <summary>
	/// 前回遊んだステージを読み込み、監視カメラの位置を決める
	/// </summary>
	void InitStageView();

	/// <summary>
	/// 監視カメラの首振りと切り替えの更新
	/// </summary>
	void UpdateCamera();

	/// <summary>
	/// 監視カメラの映像を描く
	/// </summary>
	void DrawStageView();

	/// <summary>
	/// カメラを切り替えた瞬間の砂嵐を描く
	/// </summary>
	void DrawCut() const;

	/// <summary>
	/// 背景のためにかけたフォグと背景色を元に戻す
	/// </summary>
	void ResetFog() const;

private:
	//タイトル画面の状態
	enum class TitleState
	{
		Intro,
		Press,
		Menu,
		Credit,
		Connect
	};

	//スタートメニューの項目
	enum class MenuItem
	{
		Start,
		Credit,
		Quit,
		Debug
	};

	//イントロのフレームカウンタ
	int introFrameCount_ = 0;

	//フェード
	Fade fade_;

	TitleState state_ = TitleState::Intro;

	//フェードアウトの後に進むシーン
	std::shared_ptr<Scene> nextScene_;

	//メニューで選んでいる項目
	int cursor_ = 0;

	//演出用のフレームカウンタ
	int effectFrame_ = 0;

	//ロゴのブレの残りフレームと量
	int shakeFrame_ = 0;
	int shakeX_ = 0;
	int shakeY_ = 0;

	//タイトルロゴの画像
	int logoHandle_ = -1;

	//切れかけの電灯のように、ロゴが暗くなる残りフレーム
	int logoFlickerFrame_ = 0;

	//背景に映すステージ(読み込めなければnullptr)
	std::shared_ptr<Stage> pStage_;

	//ステージを描いてから白黒にするための画面
	int viewScreen_ = -1;

	//監視カメラを置く位置
	std::vector<Vector3> camPositions_;

	//監視カメラごとの首を振る中心
	std::vector<Vector3> camLooks_;

	//今映しているカメラの番号
	int camIndex_ = 0;

	//今のカメラに切り替えてからのフレーム
	int camFrame_ = 0;

	//切り替えの砂嵐の残りフレーム
	int cutFrame_ = 0;

	//今のカメラの位置と注視点
	Vector3 camPos_;
	Vector3 camTarget_;

	ScreenNoise noise_;
	CursorBar cursorBar_;
	FontHandle hudFont_;
	FontHandle subFont_;
	FontHandle menuFont_;
	FontHandle guideFont_;

	//クレジットの1行(役割と名前。役割が空なら名前だけの行、両方空なら空行)
	struct CreditRow
	{
		std::wstring role;
		std::wstring name;
	};
	std::vector<CreditRow> credits_;

	//初めて遊ぶときに入るステージ(背景に映しているもの)
	StageInfo startStage_;
	bool hasStartStage_ = false;

	//裏で読み込んでいるゲームシーン
	std::shared_ptr<GameScene> pGameScene_;

	//ゲームへ入り始めてからのフレーム
	int connectFrame_ = 0;
};
