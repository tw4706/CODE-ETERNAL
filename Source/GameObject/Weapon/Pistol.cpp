#include "Pistol.h"
#include <DxLib.h>
#include "EffectManager.h"
#include <algorithm>
#include <cmath>

namespace
{
	//モデルパス
	const wchar_t* kModelPath = L"Data/MV1/Pistol.mv1";

	//移動成分・回転成分
	const Vector3 kTranslate = {5.0f,10.0f,-1.0f};
	const Vector3 kRotate = { -DX_PI_F,DX_PI_F / 2.0f,DX_PI_F / 2.0f };

	//銃モデルの銃口の位置
	const Vector3 kMuzzleOffset = { 0.0f,4.0f,-15.5f };

	//銃モデルの銃身の向き
	const Vector3 kBarrelDir = { 0.0f,0.0f,-1.0f };

	//狙っている点が近すぎて向きが求まらないとみなす距離
	constexpr float kMinAimDistance = 1.0f;

	//回さなくてよいとみなす角度
	constexpr float kMinAimAngle = 0.0001f;
}

Pistol::Pistol()
{
}

Pistol::~Pistol()
{
}

void Pistol::SetAmmo(int maxAmmo, int reserveAmmo)
{
	//マガジンは満タンの状態から始める
	maxAmmo_ = maxAmmo;
	ammo_ = maxAmmo;
	reserveAmmo_ = reserveAmmo;
}

void Pistol::SetTotalAmmo(int maxAmmo, int totalAmmo)
{
	//マガジンに詰められるだけ詰め、残りを予備にする
	const int total = (std::max)(totalAmmo, 0);
	maxAmmo_ = maxAmmo;
	ammo_ = (std::min)(maxAmmo, total);
	reserveAmmo_ = total - ammo_;
}

void Pistol::AddReserveAmmo(int ammo)
{
	//弾の追加
	reserveAmmo_ = (std::max)(reserveAmmo_ + ammo, 0);
}

void Pistol::Init()
{
	//モデルの読み込みと握る位置の設定
	LoadModel(kModelPath, kTranslate, kRotate);
}

void Pistol::Update()
{
}

void Pistol::Draw()
{
	model_.Draw();
}

Vector3 Pistol::GetMuzzlePos() const
{
	//ローカル空間の銃口の位置を武器のワールド行列で変換する
	return worldMat_.TransformPoint(kMuzzleOffset);
}

void Pistol::PlayMuzzleFlash()
{
	EffectManager::GetInstance().Play(EffectManager::EffectType::MuzzleFlash, GetMuzzlePos());
}

void Pistol::AimAt(const Vector3& target, float maxAngle)
{
	//銃の根元と銃口と銃身の向き
	Vector3 origin = worldMat_.TransformPoint(Vector3(0.0f, 0.0f, 0.0f));
	Vector3 muzzle = worldMat_.TransformPoint(kMuzzleOffset);
	Vector3 barrelDir = worldMat_.TransformDirection(kBarrelDir).Normalize();

	//狙っている点が近すぎる場合は回さない
	Vector3 toTarget = target - muzzle;
	if (toTarget.LengthSq() < kMinAimDistance * kMinAimDistance) return;
	Vector3 targetDir = toTarget.Normalize();

	//銃身と狙う向きの角度
	float angle = acosf(std::clamp(barrelDir.Dot(targetDir), -1.0f, 1.0f));
	if (angle < kMinAimAngle) return;

	//ずれが大きすぎるときは手から浮いて見えないよう最大の角度までにする
	if (angle > maxAngle)
	{
		Vector3 side = (targetDir - barrelDir * cosf(angle)).Normalize();
		targetDir = barrelDir * cosf(maxAngle) + side * sinf(maxAngle);
	}

	//根元を中心に銃身を狙う向きへ回す
	Matrix4x4 rot = Matrix4x4::ToMatrix4x4(MGetRotVec2(barrelDir.ToDxlibVector(), targetDir.ToDxlibVector()));
	worldMat_ = worldMat_ *
		Matrix4x4::Translate(-origin.x, -origin.y, -origin.z) * rot *
		Matrix4x4::Translate(origin.x, origin.y, origin.z);

	//モデルに行列を設定
	model_.SetMatrix(worldMat_);
}

void Pistol::UseAmmo()
{
	//弾がない場合は何もしない
	if (ammo_ <= 0) return;

	ammo_--;
}

void Pistol::Reload()
{
	//リロードできない場合は何もしない
	if (!CanReload()) return;

	//弾が少ないほうを補充する
	int fill = (std::min)(maxAmmo_ - ammo_, reserveAmmo_);
	ammo_ += fill;
	reserveAmmo_ -= fill;
}

const wchar_t* Pistol::GetModelPath()
{
	return kModelPath;
}
