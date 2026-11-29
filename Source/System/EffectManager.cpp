#include "EffectManager.h"
#include "EffekseerForDXLib.h"
#include <algorithm>
#include <cassert>

namespace
{
	/// <summary>
	/// エフェクトの読み込み設定
	/// </summary>
	struct EffectData
	{
		EffectManager::EffectType type;
		const wchar_t* path;
		float scale;
	};

	//種類ごとのパスと拡大率
	const EffectData kEffectData[] =
	{
		{ EffectManager::EffectType::KnifeBlood,		L"data/Effect/KnifeBlood.efk",		100.0f },
		{ EffectManager::EffectType::MuzzleFlash,		L"data/Effect/MuzzleFlash.efk",		1.0f },
		{ EffectManager::EffectType::WallBreak,		L"data/Effect/WallBreak.efk",		100.0f },
		{ EffectManager::EffectType::BossLandDust,		L"data/Effect/BossLandDust.efk",	100.0f },
		{ EffectManager::EffectType::Parry,			L"data/Effect/Parry.efk",			100.0f },
		{ EffectManager::EffectType::BloodHit,			L"data/Effect/BloodHit.efk",		100.0f },
		{ EffectManager::EffectType::ZombieTransform,	L"data/Effect/ZombieTransform.efk",	1.0f },
		{ EffectManager::EffectType::ZombieRelease,	L"data/Effect/ZombieRelease.efk",	1.0f },
		{ EffectManager::EffectType::KickHit,			L"data/Effect/KickHit.efk",		100.0f },
		{ EffectManager::EffectType::ItemPickup,		L"data/Effect/ItemPickup.efk",	100.0f },
		{ EffectManager::EffectType::BulletImpact,		L"data/Effect/BulletImpact.efk",	100.0f },
		{ EffectManager::EffectType::HeadShotBlood,	L"data/Effect/HeadShotBlood.efk",	100.0f },
		{ EffectManager::EffectType::FinishBlood,		L"data/Effect/FinishBlood.efk",		100.0f },
		{ EffectManager::EffectType::PlayerBlood,		L"data/Effect/PlayerBlood.efk",		100.0f },
		{ EffectManager::EffectType::ObjectLand,		L"data/Effect/ObjectLand.efk",		100.0f },
		{ EffectManager::EffectType::LandDust,			L"data/Effect/LandDust.efk",		100.0f },
		{ EffectManager::EffectType::BossStun,			L"data/Effect/BossStun.efk",		100.0f },
		{ EffectManager::EffectType::BossMelt,			L"data/Effect/BossMelt.efk",		100.0f },
		{ EffectManager::EffectType::RubbleDust,		L"data/Effect/RubbleDust.efk",		100.0f },
		{ EffectManager::EffectType::AttackWarning,	L"data/Effect/AttackWarning.efk",	100.0f },
		{ EffectManager::EffectType::EnemySpawn,		L"data/Effect/EnemySpawn.efk",		100.0f },
		{ EffectManager::EffectType::EnemyMelt,		L"data/Effect/EnemyMelt.efk",		100.0f },
		{ EffectManager::EffectType::BloodFloor,		L"data/Effect/BloodFloor.efk",		100.0f },
		{ EffectManager::EffectType::GoalReach,		L"data/Effect/GoalReach.efk",		250.0f },
		//同じ血のエフェクトを、大きさを変えて別の種類として読み込む
		{ EffectManager::EffectType::DeathBloodPool,	L"data/Effect/BloodFloor.efk",		220.0f },
		{ EffectManager::EffectType::BossDeathBlood,	L"data/Effect/FinishBlood.efk",		250.0f },
		{ EffectManager::EffectType::BossDownBlood,		L"data/Effect/BloodHit.efk",		180.0f },
	};

	//IsEffekseer3DEffectPlayingが再生中に返す値
	constexpr int kPlaying = 0;
}

EffectManager& EffectManager::GetInstance()
{
	static EffectManager instance;
	return instance;
}

void EffectManager::LoadAll()
{
	for (const auto& data : kEffectData)
	{
		//読み込み済みなら飛ばす
		if (effects_.count(data.type) > 0) continue;

		int handle = LoadEffekseerEffect(data.path, data.scale);
		assert(handle != -1 && "エフェクトの読み込みに失敗しました");

		//失敗したものは登録しない
		if (handle == -1) continue;

		effects_[data.type] = handle;
	}
}

void EffectManager::Update()
{
	//再生が終わったハンドルを外す
	handles_.erase(
		std::remove_if(handles_.begin(), handles_.end(),
			[](int handle) { return IsEffekseer3DEffectPlaying(handle) != kPlaying; }),
		handles_.end());
}

int EffectManager::Play(EffectManager::EffectType type, const Vector3& pos, const Vector3& rot)
{
	//読み込めていない場合は再生しない
	auto it = effects_.find(type);
	if (it == effects_.end()) return -1;

	int handle = PlayEffekseer3DEffect(it->second);
	if (handle == -1) return -1;

	SetPos(handle, pos);
	SetRot(handle, rot);

	handles_.push_back(handle);
	return handle;
}

void EffectManager::SetPos(int handle, const Vector3& pos)
{
	if (handle == -1) return;
	SetPosPlayingEffekseer3DEffect(handle, pos.x, pos.y, pos.z);
}

void EffectManager::SetRot(int handle, const Vector3& rot)
{
	if (handle == -1) return;
	SetRotationPlayingEffekseer3DEffect(handle, rot.x, rot.y, rot.z);
}

bool EffectManager::IsPlaying(int handle) const
{
	if (handle == -1) return false;
	return IsEffekseer3DEffectPlaying(handle) == kPlaying;
}

void EffectManager::Stop(int handle)
{
	if (handle == -1) return;
	StopEffekseer3DEffect(handle);

	//リストから外す
	handles_.erase(std::remove(handles_.begin(), handles_.end(), handle), handles_.end());
}

void EffectManager::StopAll()
{
	for (int handle : handles_)
	{
		StopEffekseer3DEffect(handle);
	}
	handles_.clear();
}

void EffectManager::Release()
{
	StopAll();

	for (auto& effect : effects_)
	{
		DeleteEffekseerEffect(effect.second);
	}
	effects_.clear();
}
