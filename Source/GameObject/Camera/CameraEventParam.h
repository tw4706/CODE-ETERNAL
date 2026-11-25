#pragma once
#include <string>
#include <unordered_map>

/// <summary>
/// 演出イベントのカメラの設定
/// </summary>
struct CameraEventParam
{
	float sideDistance = 0.0f;		//カメラの横の距離
	float backDistance = 0.0f;		//カメラの後ろの距離
	float height = 0.0f;			//カメラの高さ
	float targetHeight = 0.0f;		//敵の座標から注視点までの高さ
	float targetRate = 0.0f;		//注視点をどれだけ敵寄りにするか(0:プレイヤー 1:敵)
	float blendTime = 0.0f;			//カメラを寄せる時間
	float returnTime = 0.0f;		//通常カメラへ戻す時間
	float pushInRate = 1.0f;		//押し込み終わったときのオフセットの割合
	float pushInFov = 0.0f;			//押し込み終わったときの視野角(ラジアン)
	float syncStartFrame = 0.0f;	//アニメーションの開始フレーム
	float syncEndFrame = 0.0f;		//アニメーションの終了フレーム
	float startShakeTime = 0.0f;	//開始時の揺れの時間
	float startShakePower = 0.0f;	//開始時の揺れの強さ
	float shakeInterval = 0.0f;		//揺れの間隔
	float shakeTime = 0.0f;			//揺れの時間
	float shakePower = 0.0f;		//揺れの強さ
	bool isShakeOnStart = false;	//最初から揺らすかどうか
	float fixedSide = 0.0f;			//カメラを置く側(1:右 -1:左 0:今のカメラに近い側)
};

/// <summary>
/// カメラの設定をCSVから読み込む
/// </summary>
/// <param name="path">CSVのパス</param>
/// <returns>場面名(Biteなど)をキーにした設定</returns>
std::unordered_map<std::string, CameraEventParam> LoadCameraEventParams(const std::wstring& path);

/// <summary>
/// カメラの設定をCSVに書き戻す(説明の行と場面の並びはそのまま)
/// </summary>
/// <param name="path">CSVのパス</param>
/// <param name="params">場面名をキーにした設定</param>
/// <returns>保存できたかどうか</returns>
bool SaveCameraEventParams(const std::wstring& path, const std::unordered_map<std::string, CameraEventParam>& params);
