#include "Weapon.h"
#include "Matrix4x4.h"
#include <algorithm>

Weapon::Weapon()
{
}

Weapon::~Weapon()
{
}

void Weapon::UpdateMatrix()
{
	//フレーム番号が入っていない場合は何もしない
	if (frameId_ == -1)return;

	//フレーム番号からワールド行列を取得
	MATRIX frameMat = MV1GetFrameLocalWorldMatrix(ownerModelHandle_, frameId_);

	//手の行列
	Matrix4x4 handMat = Matrix4x4::ToMatrix4x4(frameMat);

	//武器を握っている行列
	worldMat_ = gripMat_ * handMat;

	//モデルに行列を設定
	model_.SetMatrix(worldMat_);
}

void Weapon::LoadModel(const wchar_t* modelPath, const Vector3& translate, const Vector3& rotate)
{
	//モデルの読み込み
	model_.Load(modelPath);

	//移動行列
	Matrix4x4 transMat = Matrix4x4::Translate(translate.x, translate.y, translate.z);

	//各軸の回転行列
	Matrix4x4 rotMatX = Matrix4x4::RotateX(rotate.x);
	Matrix4x4 rotMatY = Matrix4x4::RotateY(rotate.y);
	Matrix4x4 rotMatZ = Matrix4x4::RotateZ(rotate.z);

	//行列を合成して手の握っている行列に適用
	gripMat_ = rotMatX * rotMatY * rotMatZ * transMat;
}

void Weapon::SetModelHandle(int handle)
{
	ownerModelHandle_ = handle;
}

void Weapon::SetFrameID(int frameId)
{
	frameId_ = frameId;
}
