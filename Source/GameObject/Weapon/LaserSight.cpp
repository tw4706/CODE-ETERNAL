#include "LaserSight.h"
#include "EffekseerForDXLib.h"
#include <DxLib.h>
#include <cmath>

namespace
{
	//レーザーの線の画像と先端のエフェクトのパス
	const wchar_t* kLaserBeamPath = L"data/Effect/Texture/laser_beam.png";
	const wchar_t* kLaserDotPath = L"data/Effect/LaserDot.efk";

	//レーザーの太さ
	constexpr float kLaserWidth = 6.0f;

	//レーザーの先端の点の大きさ
	constexpr float kLaserDotSize = 4.0f;

	//レーザーの色
	constexpr int kLaserR = 255;
	constexpr int kLaserG = 30;
	constexpr int kLaserB = 30;

	//線が短すぎるときは描かない
	constexpr float kMinLength = 1.0f;
}

LaserSight::LaserSight()
{
}

LaserSight::~LaserSight()
{
	Stop();

	DeleteGraph(beamGraph_);
	DeleteEffekseerEffect(dotH_);
}

void LaserSight::Init()
{
	if (beamGraph_ == -1) beamGraph_ = LoadGraph(kLaserBeamPath);
	if (dotH_ == -1) dotH_ = LoadEffekseerEffect(kLaserDotPath, kLaserDotSize);
}

void LaserSight::Update(const Vector3& start, const Vector3& end, bool isHit, const Vector3& cameraPos)
{
	start_ = start;
	end_ = end;
	cameraPos_ = cameraPos;
	isActive_ = true;

	//構え始めに先端の点を再生する
	if (dotPlayH_ == -1) dotPlayH_ = PlayEffekseer3DEffect(dotH_);

	//先端の点は当たったときだけ当たった位置に出す
	GetEffekseer3DManager()->SetShown(dotPlayH_, isHit);
	SetPosPlayingEffekseer3DEffect(dotPlayH_, end.x, end.y, end.z);
}

void LaserSight::Draw() const
{
	if (!isActive_) return;

	const Vector3 toEnd = end_ - start_;
	if (toEnd.Length() < kMinLength) return;
	const Vector3 dir = toEnd.Normalize();

	//線に垂直で、カメラから見て横に広がる向き
	Vector3 side = dir.Cross(cameraPos_ - start_);
	if (side.Length() < 0.0001f)
	{
		//カメラが線の真後ろにあるときは固定の軸を使う
		const Vector3 axis = (std::fabs(dir.y) < 0.99f) ? Vector3{ 0.0f, 1.0f, 0.0f } : Vector3{ 1.0f, 0.0f, 0.0f };
		side = dir.Cross(axis);
	}
	side = side.Normalize() * (kLaserWidth * 0.5f);

	//画像の横を線の太さ、縦を線の長さに合わせた板
	const COLOR_U8 color = GetColorU8(kLaserR, kLaserG, kLaserB, 255);
	const COLOR_U8 spc = GetColorU8(0, 0, 0, 0);
	const Vector3 corner[4] = { start_ - side, start_ + side, end_ - side, end_ + side };
	const float u[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
	const float v[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const int order[6] = { 0, 1, 2, 2, 1, 3 };

	VERTEX3D vertex[6];
	for (int i = 0; i < 6; i++)
	{
		const int index = order[i];
		vertex[i].pos = corner[index].ToDxlibVector();
		vertex[i].norm = VGet(0.0f, 1.0f, 0.0f);
		vertex[i].dif = color;
		vertex[i].spc = spc;
		vertex[i].u = u[index];
		vertex[i].v = v[index];
		vertex[i].su = 0.0f;
		vertex[i].sv = 0.0f;
	}

	//加算で光らせ、奥行きは見るが書き込まない
	SetUseLighting(false);
	SetWriteZBuffer3D(false);
	SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
	DrawPolygon3D(vertex, 2, beamGraph_, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetWriteZBuffer3D(true);
	SetUseLighting(true);
}

void LaserSight::Stop()
{
	isActive_ = false;

	if (dotPlayH_ != -1)
	{
		StopEffekseer3DEffect(dotPlayH_);
		dotPlayH_ = -1;
	}
}
