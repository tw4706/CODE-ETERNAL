#pragma once
#include"Vector3.h"
#include<Dxlib.h>

//DxLibのMATRIXと同じ行ベクトル系(v * M)の行列
//平行移動は4行目(w0_～w2_)に入り、A * B は「Aを適用してからBを適用」となる
class Matrix4x4
{
public:
	float x0_, x1_, x2_, x3_;
	float y0_, y1_, y2_, y3_;
	float z0_, z1_, z2_, z3_;
	float w0_, w1_, w2_, w3_;

	Matrix4x4();
	Matrix4x4(float x0, float x1, float x2, float x3,float y0, float y1, float y2, float y3,
			  float z0, float z1, float z2, float z3,float w0, float w1, float w2, float w3);

	//行列の足し算
	Matrix4x4 operator+(const Matrix4x4& other) const;

	//行列の引き算
	Matrix4x4 operator-(const Matrix4x4& other) const;

	//行列の掛け算
	Matrix4x4 operator*(const Matrix4x4& other) const;

	//X軸回転
	static Matrix4x4 RotateX(float angle);

	//Y軸回転
	static Matrix4x4 RotateY(float angle);

	//Z軸回転
	static Matrix4x4 RotateZ(float angle);

	//平行移動
	static Matrix4x4 Translate(float x,float y,float z);

	//拡縮
	static Matrix4x4 Scale(float x, float y, float z);

	//座標の変換(平行移動を含む)
	Vector3 TransformPoint(const Vector3& pos) const;

	//方向ベクトルの変換(平行移動を含まない)
	Vector3 TransformDirection(const Vector3& dir) const;

	//単位行列
	static Matrix4x4 Identity();

	//DxLibのMatrixに変換
	MATRIX ToDxLibMatrix()const;

	//自前のMatrixに変換
	static Matrix4x4 ToMatrix4x4(const MATRIX&mat);
};

