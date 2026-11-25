#pragma once
#include"Vector3.h"

//カメラの基底クラス
//ステージとの当たり判定など、特定のカメラだけが必要なものは派生クラス側に持たせる
class CameraBase
{
public:
	CameraBase();
	virtual~CameraBase();

	virtual void Init() = 0;
	virtual void Update();

	/// <summary>
	/// 計算したカメラの位置と注視点を適用する関数
	/// </summary>
	void UpdateRenderSystem();

	/// <summary>
	/// カメラの回転
	/// </summary>
	/// <param name="yaw">ヨー角</param>
	/// <param name="pitch">ピッチ角</param>
	virtual void AddRotation(float yaw, float pitch) {}

	/// <summary>
	/// カメラのシェイク
	/// </summary>
	/// <param name="time">カメラを揺らす時間</param>
	/// <param name="power">カメラを揺らす力</param>
	void Shake(float time, float power);

	/// <summary>
	/// ズーム開始関数
	/// </summary>
	/// <param name="fov">視野角</param>
	void StartZoom(float fov);

	/// <summary>
	/// 座標の取得
	/// </summary>
	/// <returns>カメラの座標</returns>
	const Vector3& GetPos()const { return pos_; }

	/// <summary>
	/// カメラの注視点の取得
	/// </summary>
	/// <returns>カメラの注視点</returns>
	const Vector3& GetCameraTarget()const { return cameraTarget_; }

	/// <summary>
	/// ヨー角の取得
	/// </summary>
	/// <returns>ヨー角(Z軸(上下)の回転角)</returns>
	virtual float GetYaw() const { return yaw_; }

	/// <summary>
	/// ピッチ角の取得
	/// </summary>
	/// <returns>ピッチ角</returns>
	virtual float GetPitch() const { return pitch_; }

	/// <summary>
	/// カメラシェイクの更新
	/// </summary>
	/// <returns>シェイク後のカメラ座標</returns>
	Vector3 UpdateShake();
protected:
	Vector3 pos_;          //座標
	Vector3 cameraTarget_; //注視点
	float fov_;            //視野角
	float fovTarget_;      //ターゲットの視野角
	float yaw_;            //ヨー角
	float pitch_;          //ピッチ角
	float currentYaw_;     //現在のヨー角
	float currentPitch_;   //現在のピッチ角

	float shakeTime_;      //シェイク時間
	float shakePower_;     //シェイクの強さ
};

