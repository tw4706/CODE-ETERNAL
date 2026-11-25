#pragma once
#include "CameraBase.h"

//デバッグ用に自由に動かせるカメラ
class DebugCamera :public CameraBase
{
public:
	DebugCamera();
	virtual ~DebugCamera();

	virtual void Init() override;
	virtual void Update() override;

	/// <summary>
	/// 別のカメラと同じ位置・向きにする
	/// </summary>
	/// <param name="camera">位置と向きを写すカメラ</param>
	void CopyCamera(const CameraBase& camera);

private:
	/// <summary>
	/// マウスと右スティックで向きを変える
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	void UpdateRotate(float deltaTime);

	/// <summary>
	/// 移動入力で位置を動かす
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	void UpdateMove(float deltaTime);

	/// <summary>
	/// ヨー角とピッチ角から前方向のベクトルを求める
	/// </summary>
	/// <returns>前方向(長さ1)</returns>
	Vector3 GetForward() const;

	/// <summary>
	/// ヨー角から右方向のベクトルを求める
	/// </summary>
	/// <returns>右方向(長さ1)</returns>
	Vector3 GetRight() const;

private:
	//前のフレームのマウス座標
	int lastMouseX_ = 0;
	int lastMouseY_ = 0;

	//前のフレームでマウスの右ボタンを押していたか
	bool wasMouseDrag_ = false;
};
