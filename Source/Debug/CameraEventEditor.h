#pragma once
#include "Vector3.h"
#include <string>
#include <vector>

class PlayerCamera;
struct CameraEventParam;

/// <summary>
/// プレイヤーカメラの値をデバッグGUIで調整する
/// </summary>
class CameraEventEditor
{
public:
	CameraEventEditor();
	~CameraEventEditor();

	/// <summary>
	/// 調整画面の描画
	/// </summary>
	/// <param name="camera">調整するカメラ</param>
	/// <param name="enemyPos">演出を試すときの敵の足元</param>
	/// <param name="neckPos">演出を試すときの敵の首</param>
	/// <param name="hasTarget">試す相手がいるかどうか</param>
	/// <param name="csvPath">保存先のCSV</param>
	void Draw(PlayerCamera& camera, const Vector3& enemyPos, const Vector3& neckPos, bool hasTarget, const std::wstring& csvPath);

private:
	/// <summary>
	/// 今のカメラの様子の描画
	/// </summary>
	void DrawState(const PlayerCamera& camera) const;

	/// <summary>
	/// 通常カメラの調整
	/// </summary>
	void DrawNormalCamera(PlayerCamera& camera);

	/// <summary>
	/// 場面の選択
	/// </summary>
	void DrawTypeSelect(const PlayerCamera& camera);

	/// <summary>
	/// 選んでいる場面の値の調整
	/// </summary>
	/// <returns>値を変えたかどうか</returns>
	bool DrawEventParam(CameraEventParam& param);

	/// <summary>
	/// 選んでいる場面を試す
	/// </summary>
	void DrawTest(PlayerCamera& camera, const std::string& type, const Vector3& enemyPos, const Vector3& neckPos, bool hasTarget);

	/// <summary>
	/// CSVの保存と読み直し
	/// </summary>
	void DrawCsv(PlayerCamera& camera, const std::wstring& csvPath);

	/// <summary>
	/// 演出が始まったら、その場面を選ぶ
	/// </summary>
	void SelectPlayingType(const PlayerCamera& camera);

	/// <summary>
	/// 場面名を名前順に集める
	/// </summary>
	void CollectEventTypes(const PlayerCamera& camera);

	/// <summary>
	/// 場面名の番号を探す
	/// </summary>
	/// <returns>見つからなければ-1</returns>
	int FindTypeIndex(const std::string& type) const;

private:
	//名前順の場面名
	std::vector<std::string> eventTypes_;

	//選んでいる場面
	int typeIndex_ = 0;

	//試す演出の長さ
	float testDuration_ = 2.0f;

	//試す演出で首の位置を使うかどうか
	bool isUseNeck_ = true;

	//前のフレームに演出中だったかどうか
	bool wasEventActive_ = false;

	//前のフレームの演出の場面名
	std::string lastEventType_;

	//保存の結果の表示
	std::string saveMessage_;
};
