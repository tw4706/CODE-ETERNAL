#pragma once
#include"Model.h"
#include"Matrix4x4.h"

class Weapon
{
public:
	Weapon();
	virtual~Weapon();

	virtual void Init() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;

	/// <summary>
	/// 行列の更新
	/// </summary>
	void UpdateMatrix();

	/// <summary>
	/// モデルハンドルの設定
	/// </summary>
	/// <param name="handle">モデルハンドル</param>
	void SetModelHandle(int handle);

	/// <summary>
	/// フレーム番号の設定
	/// </summary>
	/// <param name="frameId">フレーム番号</param>
	void SetFrameID(int frameId);

	/// <summary>
	/// 透明度の設定
	/// </summary>
	/// <param name="rate"></param>
	void SetOpacity(float rate) { model_.SetOpacity(rate); }

	/// <summary>
	/// 武器のワールド行列の取得
	/// </summary>
	/// <returns>武器のワールド行列</returns>
	const Matrix4x4& GetWorldMatrix()const { return worldMat_; }

protected:
	/// <summary>
	/// モデルを読み込み、手に握るための行列を作る
	/// </summary>
	/// <param name="modelPath">モデルのパス</param>
	/// <param name="translate">手のボーンから見た武器の位置</param>
	/// <param name="rotate">手のボーンから見た武器の回転</param>
	void LoadModel(const wchar_t* modelPath, const Vector3& translate, const Vector3& rotate);

	int ownerModelHandle_=-1;							//モデルハンドル
	int frameId_=-1;									//ボーンのフレーム番号

	Model model_;										//モデル
	Matrix4x4 gripMat_=Matrix4x4::Identity();			//握る計算を行うための行列
	Matrix4x4 worldMat_=Matrix4x4::Identity();			//武器のワールド行列
};