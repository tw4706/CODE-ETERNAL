#include "ThrowObject.h"
#include "Character.h"
#include "Collider/CapsuleCollider.h"
#include "GameTime.h"
#include "EffectManager.h"
#include <DxLib.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <memory>

namespace
{
	/// <summary>
	/// 物の種類ごとの設定
	/// </summary>
	struct ThrowType
	{
		const char* type;			//種類の名前
		const wchar_t* modelPath;	//モデルのパス
		float radius;				//カプセルの半径
		float length;				//カプセルの線分の長さ
		float centerY;				//カプセルの中心の高さ
		bool isVertical;			//カプセルを縦に置くかどうか
	};

	const ThrowType kThrowTypes[] =
	{
		{ "Throw_Car", L"Data/MV1/Throw_Car.mv1", 80.0f, 270.0f, 80.0f, false },
		{ "Throw_Forklift", L"Data/MV1/Throw_Forklift.mv1", 70.0f, 190.0f, 75.0f, false },
		{ "Throw_Drum", L"Data/MV1/Throw_Drum.mv1", 30.0f, 30.0f, 45.0f, true },
		{ "Throw_Concrete", L"Data/MV1/Throw_Concrete.mv1", 40.0f, 60.0f, 40.0f, false },
	};

	//飛んでいる時間
	constexpr float kFlyTime = 1.5f;

	//一番高いところの高さ
	constexpr float kFlyHeight = 500.0f;

	//着地のダメージが届く、物の周りの余白
	constexpr float kLandHitMargin = 30.0f;

	//予測線を床から浮かせる高さ
	constexpr float kMarkerHeight = 3.0f;

	//予測線の色
	constexpr unsigned int kMarkerColor = 0xff2020;

	//予測線の内側の濃さ
	constexpr int kMarkerFillAlpha = 120;

	//モデルが無いときのカプセルの分割数
	constexpr int kCapsuleDivNum = 8;

	//モデルが無いときのカプセルの色
	constexpr unsigned int kCapsuleColor = 0x808080;

	/// <summary>
	/// 種類の名前から設定を探す
	/// </summary>
	const ThrowType* FindThrowType(const std::string& type)
	{
		for (const ThrowType& throwType : kThrowTypes)
		{
			if (type == throwType.type) return &throwType;
		}
		return nullptr;
	}
}

ThrowObject::ThrowObject(const std::string& type, bool isRotated) :
	type_(type),
	isRotated_(isRotated)
{
}

ThrowObject::~ThrowObject()
{
}

void ThrowObject::Init()
{
	const ThrowType* pType = FindThrowType(type_);
	assert(pType && "知らない物の種類です");
	if (!pType) return;

	//モデルがあれば読み込む
	if (std::filesystem::exists(pType->modelPath))
	{
		model_.Load(pType->modelPath);
	}

	if (isRotated_)
	{
		rotate_.y = DX_PI_F * 0.5f;
	}

	//位置は自分で動かすので、押されて動かないようにする
	SetSide(Side::Neutral);
	SetIsStatic(true);

	//カプセルの向き
	Vector3 axis = GetLongAxis();
	if (pType->isVertical)
	{
		axis = Vector3(0.0f, 1.0f, 0.0f);
	}

	//上から見た大きさの半分
	halfWidth_ = pType->radius;
	halfLength_ = pType->isVertical ? pType->radius : pType->radius + pType->length * 0.5f;

	//当たり判定の追加
	auto pCollider = std::make_unique<CapsuleCollider>(pType->radius, pType->length, Vector3(0.0f, pType->centerY, 0.0f));
	pCollider->SetAxis(axis);
	pCollider_ = pCollider.get();
	AddComponent(std::move(pCollider));
}

void ThrowObject::Update()
{
	if (!isFlying_) return;

	flyTime_ += GameTime::GetDeltaTime();
	const float rate = (std::min)(flyTime_ / kFlyTime, 1.0f);

	//着地点へまっすぐ進みながら、高さだけ放物線にする
	Vector3 pos = Vector3::Lerp(startPos_, targetPos_, rate);
	pos.y += kFlyHeight * 4.0f * rate * (1.0f - rate);
	SetPos(pos);

	if (rate >= 1.0f)
	{
		Land();
	}
}

void ThrowObject::Draw()
{
	if (isFlying_)
	{
		DrawLandMarker();
	}

	if (model_.GetHandle() != -1)
	{
		model_.SetMatrix(GetWorldMatrix());
		model_.Draw();
		return;
	}

	//モデルが無い場合はカプセルを描画
	if (!pCollider_) return;
	DrawCapsule3D(pCollider_->GetWorldA().ToDxlibVector(), pCollider_->GetWorldB().ToDxlibVector(),
		pCollider_->GetRadius(), kCapsuleDivNum, kCapsuleColor, kCapsuleColor, FALSE);
}

void ThrowObject::SetLandArea(const Vector3& min, const Vector3& max)
{
	landAreaMin_ = min;
	landAreaMax_ = max;
}

void ThrowObject::Launch(const Vector3& targetPos, const std::weak_ptr<Character>& pTarget, int damage)
{
	if (isFlying_ || !pCollider_) return;

	//物の大きさの分だけ壁から離して、床の高さに落とす
	const Vector3 axis = GetLongAxis();
	const float halfX = std::abs(axis.x) * halfLength_ + std::abs(axis.z) * halfWidth_;
	const float halfZ = std::abs(axis.z) * halfLength_ + std::abs(axis.x) * halfWidth_;
	targetPos_.x = std::clamp(targetPos.x, landAreaMin_.x + halfX, landAreaMax_.x - halfX);
	targetPos_.y = GetPos().y;
	targetPos_.z = std::clamp(targetPos.z, landAreaMin_.z + halfZ, landAreaMax_.z - halfZ);

	startPos_ = GetPos();
	flyTime_ = 0.0f;
	pLandTarget_ = pTarget;
	landDamage_ = damage;
	isFlying_ = true;

	//飛んでいる間は誰にも当たらない
	pCollider_->SetIsEnabled(false);
}

bool ThrowObject::IsBlocking(const Vector3& start, const Vector3& end, float margin) const
{
	if (isFlying_ || !pCollider_) return false;

	//物の高さで調べる
	const float y = pCollider_->GetWorldA().y;
	const Vector3 from(start.x, y, start.z);
	const Vector3 to(end.x, y, end.z);

	return HitCheck::SegmentCapsule(from, to, pCollider_->GetWorldA(), pCollider_->GetWorldB(),
		pCollider_->GetRadius() + margin).has_value();
}

float ThrowObject::GetDistance(const Vector3& pos) const
{
	if (!pCollider_) return 0.0f;

	Vector3 toObject = HitCheck::ClosestPointOnSegment(pos, pCollider_->GetWorldA(), pCollider_->GetWorldB()) - pos;
	toObject.y = 0.0f;
	return toObject.Length();
}

void ThrowObject::Land()
{
	isFlying_ = false;
	pCollider_->SetIsEnabled(true);
	EffectManager::GetInstance().Play(EffectManager::EffectType::ObjectLand, GetPos());

	auto pTarget = pLandTarget_.lock();
	if (!pTarget) return;

	//上から見て物の四角に重なっていたらダメージを与える(OnDamageを通るのでパリィもできる)
	const Vector3 toTarget = pTarget->GetPos() - GetPos();
	const Vector3 axis = GetLongAxis();
	const float alongLong = std::abs(toTarget.x * axis.x + toTarget.z * axis.z);
	const float alongShort = std::abs(toTarget.x * axis.z - toTarget.z * axis.x);
	if (alongLong <= halfLength_ + kLandHitMargin && alongShort <= halfWidth_ + kLandHitMargin)
	{
		pTarget->OnDamage(landDamage_);
	}
}

void ThrowObject::DrawLandMarker() const
{
	const Vector3 axis = GetLongAxis();
	const Vector3 longAxis = axis * halfLength_;
	const Vector3 shortAxis = Vector3(axis.z, 0.0f, -axis.x) * halfWidth_;

	//物の大きさの四角の角
	Vector3 center = targetPos_;
	center.y += kMarkerHeight;
	const Vector3 cornerDirs[] =
	{
		longAxis + shortAxis,
		longAxis - shortAxis,
		longAxis * -1.0f - shortAxis,
		shortAxis - longAxis,
	};

	//枠
	constexpr int kCornerNum = 4;
	for (int i = 0; i < kCornerNum; ++i)
	{
		const Vector3 from = center + cornerDirs[i];
		const Vector3 to = center + cornerDirs[(i + 1) % kCornerNum];
		DrawLine3D(from.ToDxlibVector(), to.ToDxlibVector(), kMarkerColor);
	}

	//内側の塗りを広げて、落ちてくるまでの時間を見せる
	const float rate = (std::min)(flyTime_ / kFlyTime, 1.0f);
	VECTOR fill[kCornerNum];
	for (int i = 0; i < kCornerNum; ++i)
	{
		fill[i] = (center + cornerDirs[i] * rate).ToDxlibVector();
	}
	SetUseLighting(FALSE);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kMarkerFillAlpha);
	DrawTriangle3D(fill[0], fill[1], fill[2], kMarkerColor, TRUE);
	DrawTriangle3D(fill[0], fill[2], fill[3], kMarkerColor, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetUseLighting(TRUE);
}

Vector3 ThrowObject::GetLongAxis() const
{
	return isRotated_ ? Vector3(1.0f, 0.0f, 0.0f) : Vector3(0.0f, 0.0f, 1.0f);
}

const wchar_t* ThrowObject::GetModelPath(const std::string& type)
{
	const ThrowType* pType = FindThrowType(type);
	return pType ? pType->modelPath : nullptr;
}
