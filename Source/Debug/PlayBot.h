#pragma once
//===========================================================
// 【一時的なコード】自動プレイによるデバッグ検証用ボット
// 起動オプション「-playtest 出力フォルダ」のときだけ動く
// 検証が終わったらファイルごと削除してよい
//===========================================================
#include <string>

class SceneManager;

class PlayBot
{
public:
	//起動オプションを読む(DxLib_Initより前に呼ぶ)
	static void ParseCommandLine();

	//自動プレイ中か
	static bool IsEnabled();

	//シーンの更新の後に呼ぶ(次のフレームの入力を決める)
	static void Update(SceneManager& sceneManager);

	//描画の後、画面に反映する前に呼ぶ(スクリーンショット)
	static void AfterDraw();

	//1フレームにかかった時間(ミリ秒)
	static void ReportFrameTime(double ms);

	//終わってよいか
	static bool IsFinished();

	//終了時のまとめ
	static void Terminate();

	//ログに書く
	static void Log(const char* format, ...);
};
