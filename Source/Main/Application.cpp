#include "Application.h"
#include "SceneManager.h"
#include "TitleScene.h"
#include "FontHandle.h"
#include "SaveData.h"
#include "DebugGui.h"
#include "GameTime.h"
#include "Input.h"
#include "Game.h"
#include "EffekseerForDXLib.h"
#include "EffectManager.h"
#include "SoundManager.h"
#include "MovieCapture.h"
#include "PlayBot.h"	//TEMP playtest
#include "Game/GameScene.h"
#include "Stage/StageData.h"
#include<algorithm>
#include<Dxlib.h>
#include<memory>

namespace
{
	//ステージの一覧
	const wchar_t* const kStageListPath = L"data/CSV/StageList.csv";

	//説明カードの動画を録るステージ
	const char* const kMovieStageId = "Tutorial";

	/// <summary>
	/// ウィンドウが作業領域に収まる倍率
	/// </summary>
	double GetFitWindowRate()
	{
		RECT work = {};
		SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0);

		//タイトルバーと枠の大きさ
		RECT frame = { 0, 0, Game::kScreenWidth, Game::kScreenHeight };
		AdjustWindowRect(&frame, WS_OVERLAPPEDWINDOW, false);
		const int frameW = (frame.right - frame.left) - Game::kScreenWidth;
		const int frameH = (frame.bottom - frame.top) - Game::kScreenHeight;

		const double rateX = static_cast<double>(work.right - work.left - frameW) / Game::kScreenWidth;
		const double rateY = static_cast<double>(work.bottom - work.top - frameH) / Game::kScreenHeight;
		return (std::min)({ 1.0, rateX, rateY });
	}
}

Application::Application()
{
}

Application::~Application()
{
}

Application& Application::GetInstance()
{
	static Application instance;
	return instance;
}


bool Application::Init()
{
	//ウィンドウモード設定
	ChangeWindowMode(true);

	//TEMP playtest
	PlayBot::ParseCommandLine();
	if (PlayBot::IsEnabled()) { SetWaitVSyncFlag(false); SetAlwaysRunFlag(true); }

	//ウィンドウのタイトル変更
	SetMainWindowText(L"CODE:ETERNAL");

	//画面のサイズ変更
	SetGraphMode(Game::kScreenWidth, Game::kScreenHeight, Game::kColorBitNum);

	//画面に収まらないときはウィンドウを縮める
	SetWindowSizeExtendRate(GetFitWindowRate());

	//フルスクリーンはデスクトップの解像度に引き伸ばす
	SetFullScreenResolutionMode(DX_FSRESOLUTIONMODE_DESKTOP);
	SetFullScreenScalingMode(DX_FSSCALINGMODE_BILINEAR);

	//DirectX9を使用するようにする。(DirectX11も可)
	//Effekseerを使用するには必ず設定する。
	SetUseDirect3DVersion(DX_DIRECT3D_11);

	if (DxLib_Init() == -1)		//ＤＸライブラリ初期化処理
	{
		return false;				//エラーが起きたら直ちに終了
	}

	SetDrawScreen(DX_SCREEN_BACK);

	//同梱のフォントを使えるようにする(シーンがフォントを作る前に行う)
	GameFont::Load();

	//------------------------------//
	// エフェクトの初期化
	//------------------------------//
	{
		//Effekseerを初期化する。
		//引数には画面に表示する最大パーティクル数を設定する。
		if (Effkseer_Init(8000) == -1)
		{
			DxLib_End();
			return false;
		}

		//フルスクリーンウインドウの切り替えでリソースが消えるのを防ぐ。
		//Effekseerを使用する場合は必ず設定する。
		SetChangeScreenModeGraphicsSystemResetFlag(false);

		//DXライブラリのデバイスロストした時のコールバックを設定する。
		//ウインドウとフルスクリーンの切り替えが発生する場合は必ず実行する。
		//ただし、DirectX11を使用する場合は実行する必要はない。
		Effekseer_SetGraphicsDeviceLostCallbackFunctions();

		//Effekseerに2D描画の設定をする。
		Effekseer_Set2DSetting(Game::kScreenWidth, Game::kScreenHeight);

		//Zバッファを有効にする。
		//Effekseerを使用する場合、2DゲームでもZバッファを使用する。
		SetUseZBuffer3D(true);

		//Zバッファへの書き込みを有効にする。
		//Effekseerを使用する場合、2DゲームでもZバッファを使用する。
		SetWriteZBuffer3D(true);
	}

	//エフェクトの読み込み
	EffectManager::GetInstance().LoadAll();

	//音の読み込み
	SoundManager::GetInstance().LoadAll();

	//デバッグ用のGUIの初期化
	DebugGui::Init();

	return true;
}

void Application::Run()
{
	//セーブデータの読み込み
	SaveData saveData;
	saveData.Load();

	//シーンの作成
	SceneManager sceneManager(saveData);

	//シーンの切り替え
	//説明カードの動画を録るときは、チュートリアルを直接開いて決めた入力だけで動かす
	MovieCapture::ParseCommandLine();
	if (MovieCapture::IsRequested())
	{
		for (const StageInfo& stage : LoadStageList(kStageListPath))
		{
			if (stage.id != kMovieStageId) continue;
			sceneManager.ChangeScene(std::make_shared<GameScene>(sceneManager, stage, true));
			break;
		}
		Input::GetInstance().SetVirtualEnabled(true);
		SetAlwaysRunFlag(true);
	}
	else
	{
		sceneManager.ChangeScene(std::make_shared<TitleScene>(sceneManager));
		if (PlayBot::IsEnabled()) Input::GetInstance().SetVirtualEnabled(true);	//TEMP playtest
	}

#ifdef _DEBUG
	//デバッグ時のFPS表示用変数
	int nowFps = 0;
#endif
	while (ProcessMessage() != -1)
	{
		LONGLONG start = GetNowHiPerformanceCount();

		UpdateScreenMode();

		//前のフレーム描画を削除
		ClearDrawScreen();

		GameTime::SetDeltaTime(1.0f / 60.0f);
		Input::GetInstance().Update();

		DebugGui::BeginFrame();

		sceneManager.Update();
		PlayBot::Update(sceneManager);	//TEMP playtest
		SoundManager::GetInstance().Update();
		Effekseer_Sync3DSetting();
		UpdateEffekseer3D();
		EffectManager::GetInstance().Update();
		sceneManager.Draw();
		DrawEffekseer3D();

		//動画を録るときは、デバッグの表示を描く前に画面を保存する
		MovieCapture::CaptureFrame();
		if (MovieCapture::IsFinished()) break;
		PlayBot::AfterDraw();	//TEMP playtest
		if (PlayBot::IsFinished()) break;	//TEMP playtest

		//FPSの表示
#ifdef _DEBUG
		DrawFormatString(Game::kScreenWidth-128, 0, GetColor(255, 255, 0), L"FPS:%d", nowFps);
#endif

		DebugGui::EndFrame();

		if (CheckHitKey(KEY_INPUT_ESCAPE) || isRequestedEnd_)
		{
			break;
		}

		//画面に反映
		ScreenFlip();
		PlayBot::ReportFrameTime((GetNowHiPerformanceCount() - start) / 1000.0);	//TEMP playtest

		//ゲーム速度がどのPCでも同じスピードになる
		while (!PlayBot::IsEnabled() && GetNowHiPerformanceCount() - start < 16667)
		{

		}
#ifdef _DEBUG
		//実測フレーム時間からFPSを算出
		LONGLONG frameTime = GetNowHiPerformanceCount() - start;
		if (frameTime > 0)
		{
			nowFps = static_cast<int>(1000000LL / frameTime);
		}
#endif
	}
}

void Application::UpdateScreenMode()
{
	const bool isPressed = CheckHitKey(KEY_INPUT_F11) != 0;
	const bool isTriggered = isPressed && !wasScreenKeyPressed_;
	wasScreenKeyPressed_ = isPressed;
	if (!isTriggered) return;

	isWindowMode_ = !isWindowMode_;
	ChangeWindowMode(isWindowMode_);

	//切り替えると描画の設定が戻るので設定し直す
	SetDrawScreen(DX_SCREEN_BACK);
	SetUseZBuffer3D(true);
	SetWriteZBuffer3D(true);
}

void Application::Terminate()
{
	//メモリの開放
	PlayBot::Terminate();	//TEMP playtest
	DebugGui::Terminate();
	EffectManager::GetInstance().Release();
	Effkseer_End();
	SoundManager::GetInstance().Release();
	DxLib_End();				//ＤＸライブラリ使用の終了処理

	//フォントはDxLibが消した後に解放する
	GameFont::Unload();
}
