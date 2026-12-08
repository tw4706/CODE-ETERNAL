#include "SoundManager.h"
#include "SoundFalloff.h"
#include "CSV.h"
#include <DxLib.h>
#include <algorithm>
#include <cassert>

namespace
{
	/// <summary>
	/// BGMの読み込み設定
	/// </summary>
	struct BgmData
	{
		SoundManager::BgmType type;
		const wchar_t* path;	//空なら読み込まない
		int volume;				//0から255
	};

	/// <summary>
	/// SEの読み込み設定
	/// </summary>
	struct SeData
	{
		SoundManager::SeType type;
		const wchar_t* path;	//空なら読み込まない
		int volume;				//0から255
		int count;				//同時に鳴らせる数
		float minDistance;		//3Dで鳴らしたとき、ここまでは最大の音量
		float maxDistance;		//3Dで鳴らしたとき、ここで聞こえなくなる
	};

	//種類ごとのパスと音量
	const BgmData kBgmData[] =
	{
		{ SoundManager::BgmType::Title,		L"data/Sound/BGM/titleBGM.mp3",	160 },
		{ SoundManager::BgmType::StageSelect,	L"data/Sound/BGM/stageSelectBGM.mp3",	160 },
		{ SoundManager::BgmType::Game,		L"data/Sound/BGM/gameBGM.mp3",	160 },
		{ SoundManager::BgmType::GameAlert,	L"data/Sound/BGM/game_zombieBGM.mp3",	160 },
		{ SoundManager::BgmType::ScoreAttack,	L"data/Sound/BGM/scoreAttackBGM.mp3",	160 },
		{ SoundManager::BgmType::Boss,		L"data/Sound/BGM/bossBattleBGM.mp3",	160 },
		{ SoundManager::BgmType::Result,		L"data/Sound/BGM/resultBGM.mp3",	160 },
		{ SoundManager::BgmType::GameOver,		L"data/Sound/BGM/gameOverBGM.mp3",	180 },
		{ SoundManager::BgmType::GameClear,	L"data/Sound/BGM/gameClearBGM.mp3",	180 },
	};

	const SeData kSeData[] =
	{
		{ SoundManager::SeType::Decide,			L"data/Sound/SE/decide_title.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::Cancel,			L"data/Sound/SE/canncel.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::CursorMove,		L"data/Sound/SE/stageSelect_move.mp3",	220,	2,	0.0f,	0.0f },
		{ SoundManager::SeType::Shot,				L"data/Sound/SE/player_shot.mp3",	220,	4,	0.0f,	0.0f },
		{ SoundManager::SeType::EmptyShot,		L"data/Sound/SE/none_bullet.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::Reload,			L"data/Sound/SE/reload_start.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::ReloadEnd,		L"data/Sound/SE/reload_end.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::Knife,			L"data/Sound/SE/knife_emptyAttack.mp3",	220,	2,	0.0f,	0.0f },
		{ SoundManager::SeType::Kick,				L"data/Sound/SE/player_kick.mp3",	220,	2,	0.0f,	0.0f },
		{ SoundManager::SeType::Parry,			L"data/Sound/SE/parry.mp3",			220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::Disguise,			L"data/Sound/SE/disguise_player.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::DisguiseRelease,	L"data/Sound/SE/disguise_cancel.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::PlayerHit,		L"data/Sound/SE/player_damage.mp3",	220,	2,	0.0f,	0.0f },
		{ SoundManager::SeType::EnemyHit,			L"data/Sound/SE/zombie_damage.mp3",	220,	4,	300.0f,	3000.0f },
		{ SoundManager::SeType::HeadShot,			L"data/Sound/SE/zombie_headShot.mp3",	220,	2,	300.0f,	3000.0f },
		{ SoundManager::SeType::WallBreak,		L"data/Sound/SE/wall_break.mp3",	220,	1,	500.0f,	5000.0f },
		{ SoundManager::SeType::BossLand,			L"data/Sound/SE/boss_land.mp3",	220,	1,	500.0f,	5000.0f },
		{ SoundManager::SeType::ZombieVoice,		L"data/Sound/SE/zombie_voice_1.mp3",	200,	2,	200.0f,	2500.0f },
		{ SoundManager::SeType::ZombieVoice,		L"data/Sound/SE/zombie_voice_2.mp3",	200,	2,	200.0f,	2500.0f },
		{ SoundManager::SeType::ZombieVoice,		L"data/Sound/SE/zombie_voice_3.mp3",	200,	2,	200.0f,	2500.0f },
		{ SoundManager::SeType::ZombieVoice,		L"data/Sound/SE/zombie_voice_4.mp3",	200,	2,	200.0f,	2500.0f },
		{ SoundManager::SeType::TextType,			L"data/Sound/SE/key_input.mp3",		180,	2,	0.0f,	0.0f },
		//リザルトの音(専用の音ができるまで今ある音で代用)
		{ SoundManager::SeType::ResultCount,		L"data/Sound/SE/key_input.mp3",		150,	4,	0.0f,	0.0f },
		{ SoundManager::SeType::ResultRank,		L"data/Sound/SE/boss_tyakuti.mp3",	230,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::NewRecord,		L"data/Sound/SE/decide_title.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::TitleDecide,		L"data/Sound/SE/title_decide.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::YariCharge,		L"data/Sound/SE/yariZombie_chage.mp3",	220,	2,	300.0f,	3000.0f },
		{ SoundManager::SeType::ZombieBite,		L"data/Sound/SE/zombie_biteAttack.mp3",	220,	1,	300.0f,	3000.0f },
		{ SoundManager::SeType::EnemyDeath,		L"data/Sound/SE/enemy_death.mp3",	220,	4,	300.0f,	3000.0f },
		{ SoundManager::SeType::BossDeathVoice,	L"data/Sound/SE/boss_death_voice.mp3",	230,	1,	500.0f,	5000.0f },
		{ SoundManager::SeType::BossDeathDown,	L"data/Sound/SE/boss_death_down.mp3",	230,	1,	500.0f,	5000.0f },
		{ SoundManager::SeType::ZombieScream,		L"data/Sound/SE/zombieBoice.mp3",	220,	2,	300.0f,	3000.0f },
		{ SoundManager::SeType::YariThrust,		L"data/Sound/SE/yariZombie_attack.mp3",	220,	2,	300.0f,	3000.0f },
		{ SoundManager::SeType::BossScream,		L"data/Sound/SE/boss_scream.mp3",	230,	1,	500.0f,	5000.0f },
		{ SoundManager::SeType::ItemGet,			L"data/Sound/SE/item_get.mp3",		220,	2,	0.0f,	0.0f },
		{ SoundManager::SeType::GameStart,		L"data/Sound/SE/game_start.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::PlayerWalk,		L"data/Sound/SE/player_walk.mp3",	160,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::PlayerRun,		L"data/Sound/SE/player_run.mp3",	180,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::ZombieWalk,		L"data/Sound/SE/zombie_walk.mp3",	160,	2,	0.0f,	0.0f },
		{ SoundManager::SeType::PlayerRunStep,	L"data/Sound/SE/player_walk.mp3",	210,	2,	0.0f,	0.0f },
		{ SoundManager::SeType::EnemyPrevAttack,	L"data/Sound/SE/enemy_prevattack.mp3",	220,	3,	300.0f,	3000.0f },
		{ SoundManager::SeType::BossDown,			L"data/Sound/SE/boss_down.mp3",	230,	1,	500.0f,	5000.0f },
		{ SoundManager::SeType::PlayerFallGround,	L"data/Sound/SE/player_fall_ground.mp3",	220,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::FinishStrike,		L"data/Sound/SE/player_finishAttack_renda.mp3",	220,	3,	0.0f,	0.0f },
		{ SoundManager::SeType::FinishAttack,		L"data/Sound/SE/player_finishAttack.mp3",	230,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::TimeAlert,		L"data/Sound/SE/scoreAttack_alert.mp3",	200,	1,	0.0f,	0.0f },
		{ SoundManager::SeType::StageStart,		L"data/Sound/SE/stageSelect_decide.mp3",	220,	1,	0.0f,	0.0f },
	};

	//声の設定のCSV
	const wchar_t* const kVoiceCsvPath = L"data/CSV/PlayerVoice.csv";

	/// <summary>
	/// 声の種類の名前(CSVのType列)を変換する
	/// </summary>
	bool ToVoiceType(const std::string& name, SoundManager::VoiceType& type)
	{
		if (name == "Knife")			{ type = SoundManager::VoiceType::Knife;		return true; }
		if (name == "Kick")			{ type = SoundManager::VoiceType::Kick;		return true; }
		if (name == "Parry")			{ type = SoundManager::VoiceType::Parry;		return true; }
		if (name == "Damage")		{ type = SoundManager::VoiceType::Damage;		return true; }
		if (name == "Finish")		{ type = SoundManager::VoiceType::Finish;		return true; }

		assert(false && "声のTypeの書き間違い");
		return false;
	}

	//1フレームに進めるフェードの割合
	constexpr float kFadeSpeed = 0.05f;

	//2曲の音量を入れ替えるときに1フレームに進める割合
	constexpr float kSubBgmFadeSpeed = 0.02f;

	//CheckSoundMemが再生中に返す値
	constexpr int kPlaying = 1;

	/// <summary>
	/// 空いている複製からランダムに選ぶ。すべて鳴っていれば先頭を返す
	/// </summary>
	int PickHandle(const std::vector<int>& handles)
	{
		std::vector<int> freeHandles;
		for (int handle : handles)
		{
			if (CheckSoundMem(handle) != kPlaying) freeHandles.push_back(handle);
		}
		if (freeHandles.empty()) return handles.front();
		return freeHandles[GetRand(static_cast<int>(freeHandles.size()) - 1)];
	}

	constexpr int kMaxPan = 160;
}

SoundManager& SoundManager::GetInstance()
{
	static SoundManager instance;
	return instance;
}

void SoundManager::LoadAll()
{
	//BGMはファイルから少しずつ読みながら鳴らす
	const int prevDataType = GetCreateSoundDataType();
	SetCreateSoundDataType(DX_SOUNDDATATYPE_FILE);

	for (const auto& data : kBgmData)
	{
		//パスが空・読み込み済みなら飛ばす
		if (data.path[0] == L'\0' || bgms_.count(data.type) > 0) continue;

		int handle = LoadSoundMem(data.path);
		assert(handle != -1 && "BGMの読み込みに失敗しました");
		if (handle == -1) continue;

		bgms_[data.type] = { handle, data.volume };
	}

	SetCreateSoundDataType(prevDataType);

	//SEは読み込み済みなら読み直さない
	const bool isSeLoaded = !ses_.empty();
	for (const auto& data : kSeData)
	{
		if (isSeLoaded) break;

		//パスが空なら飛ばす
		if (data.path[0] == L'\0') continue;

		int handle = LoadSoundMem(data.path);
		assert(handle != -1 && "SEの読み込みに失敗しました");
		if (handle == -1) continue;

		//同じ種類の2行目からは言い方違いとして足す(設定は1行目を使う)
		const bool isFirst = ses_.count(data.type) == 0;
		Se& se = ses_[data.type];
		if (isFirst)
		{
			se.volume = data.volume;
			se.minDistance = data.minDistance;
			se.maxDistance = data.maxDistance;
		}
		se.handles.push_back(handle);

		//同時に鳴らす分を複製
		for (int i = 1; i < data.count; i++)
		{
			int copy = DuplicateSoundMem(handle);
			if (copy != -1) se.handles.push_back(copy);
		}
	}

	LoadVoices();
}

void SoundManager::LoadVoices()
{
	if (!voices_.empty()) return;

	const CSV::Table csv = CSV::Read(kVoiceCsvPath);
	const int typeCol = CSV::FindColumn(csv, "Type");
	const int pathCol = CSV::FindColumn(csv, "Path");
	const int volumeCol = CSV::FindColumn(csv, "Volume");
	const int intervalCol = CSV::FindColumn(csv, "IntervalMs");
	const int interruptCol = CSV::FindColumn(csv, "Interrupt");
	assert(typeCol != -1 && pathCol != -1 && volumeCol != -1 && intervalCol != -1 && interruptCol != -1 && "声のCSVに列がありません");

	//同じTypeの行は言い方違いとして順番に使う
	for (size_t i = 1; i < csv.size(); ++i)
	{
		const CSV::Row& row = csv[i];

		SoundManager::VoiceType type;
		if (!ToVoiceType(CSV::GetCell(row, typeCol), type)) continue;

		int handle = LoadSoundMem(CSV::ToWString(CSV::GetCell(row, pathCol)).c_str());
		assert(handle != -1 && "声の読み込みに失敗しました");
		if (handle == -1) continue;

		//設定はそのTypeの最初の行を使う
		Voice& voice = voices_[type];
		if (voice.handles.empty())
		{
			voice.volume = CSV::ToInt(CSV::GetCell(row, volumeCol));
			voice.intervalMs = CSV::ToInt(CSV::GetCell(row, intervalCol));
			voice.isInterrupt = CSV::ToInt(CSV::GetCell(row, interruptCol)) != 0;
		}
		voice.handles.push_back(handle);
	}
}

void SoundManager::Update()
{
	if (isPaused_) return;

	//鳴り終わった3Dの音を一覧から外す
	std::erase_if(playingSe3Ds_, [](const PlayingSe3D& se) { return CheckSoundMem(se.handle) != kPlaying; });

	//3Dの音の音量と左右
	for (const auto& se : playingSe3Ds_)
	{
		//表から基本音量とmin・maxを引く
		auto it = ses_.find(se.type);
		if (it == ses_.end()) continue;
		const Se& data = it->second;

		//聞く位置から音までの距離
		const Vector3 toSound = se.pos - listenerPos_;
		const float distance = toSound.Length();

		//音量
		const float volume = data.volume * SoundFalloff:: Strength(distance,data.minDistance,data.maxDistance)* seVolumeRate_;	// 基本音量 × Strength × seVolumeRate_
		ChangeVolumeSoundMem(static_cast<int>(volume), se.handle);

		//左右
		int pan = 0;
		if (distance > 1.0f)
		{
			pan = static_cast<int>(toSound.Normalize().Dot(listenerRight_) * kMaxPan);
		}
		ChangePanSoundMem(pan, se.handle);
	}

	//2曲の音量を少しずつ入れ替える
	const float subTarget = isSubBgmActive_ ? 1.0f : 0.0f;
	if (subBgmRate_ != subTarget)
	{
		subBgmRate_ = (subBgmRate_ < subTarget)
			? (std::min)(subBgmRate_ + kSubBgmFadeSpeed, subTarget)
			: (std::max)(subBgmRate_ - kSubBgmFadeSpeed, subTarget);
		ApplyBgmVolume();
	}

	if (fadeState_ == FadeState::None) return;

	if (fadeState_ == FadeState::FadeOut)
	{
		fadeRate_ -= kFadeSpeed;
		if (fadeRate_ <= 0.0f)
		{
			fadeRate_ = 0.0f;

			//フェードアウトしきったら次のBGMへ
			if (hasNextBgm_)
			{
				hasNextBgm_ = false;
				StartBgm(nextBgm_, nextHasSubBgm_, nextSubBgm_);
			}
			else
			{
				StopBgm();
			}
			return;
		}
	}
	else
	{
		fadeRate_ += kFadeSpeed;
		if (fadeRate_ >= 1.0f)
		{
			fadeRate_ = 1.0f;
			fadeState_ = FadeState::None;
		}
	}

	ApplyBgmVolume();
}

void SoundManager::PlayBgm(SoundManager::BgmType type)
{
	isSubBgmActive_ = false;
	RequestBgm(type, false, type);
}

void SoundManager::PlayBgm(SoundManager::BgmType type, SoundManager::BgmType subType)
{
	RequestBgm(type, true, subType);
}

void SoundManager::RequestBgm(SoundManager::BgmType type, bool hasSub, SoundManager::BgmType subType)
{
	const bool isSameSub = hasSubBgm_ == hasSub && (!hasSub || subBgm_ == subType);
	if (isBgmPlaying_ && currentBgm_ == type && isSameSub)
	{
		//フェードアウト中なら同じBGMのまま戻す
		if (fadeState_ == FadeState::FadeOut)
		{
			fadeState_ = FadeState::FadeIn;
			hasNextBgm_ = false;
		}
		return;
	}

	//再生中のBGMがなければすぐ始める
	if (!isBgmPlaying_)
	{
		StartBgm(type, hasSub, subType);
		return;
	}

	//今のBGMをフェードアウトしてから切り替える
	nextBgm_ = type;
	nextHasSubBgm_ = hasSub;
	nextSubBgm_ = subType;
	hasNextBgm_ = true;
	fadeState_ = FadeState::FadeOut;
}

void SoundManager::PlayJingle(SoundManager::BgmType type)
{
	StopBgm();

	auto it = bgms_.find(type);
	if (it == bgms_.end()) return;

	jingleHandle_ = it->second.handle;
	ChangeVolumeSoundMem(static_cast<int>(it->second.volume * bgmVolumeRate_), jingleHandle_);
	if (!isPaused_) PlaySoundMem(jingleHandle_, DX_PLAYTYPE_BACK, true);
}

void SoundManager::StopBgmSound()
{
	//次の曲が始まったらジングルは切る
	if (jingleHandle_ != -1)
	{
		StopSoundMem(jingleHandle_);
		jingleHandle_ = -1;
	}

	if (!isBgmPlaying_) return;

	StopSoundMem(bgms_[currentBgm_].handle);
	if (hasSubBgm_) StopSoundMem(bgms_[subBgm_].handle);
}

void SoundManager::StopBgm()
{
	StopBgmSound();

	isBgmPlaying_ = false;
	hasSubBgm_ = false;
	hasNextBgm_ = false;
	fadeState_ = FadeState::None;
	fadeRate_ = 1.0f;
}

void SoundManager::PlaySe(SoundManager::SeType type)
{
	if (isPaused_) return;

	//読み込めていない場合は鳴らさない
	auto it = ses_.find(type);
	if (it == ses_.end()) return;

	auto& handles = it->second.handles;

	//空いている複製を使う(同じ種類に複数のファイルがあればランダム)
	const int handle = PickHandle(handles);

	//3Dで鳴っていた複製なら一覧から外す
	std::erase_if(playingSe3Ds_, [handle](const PlayingSe3D& se) { return se.handle == handle; });

	ChangePanSoundMem(0, handle);
	ChangeVolumeSoundMem(static_cast<int>(it->second.volume * seVolumeRate_), handle);
	PlaySoundMem(handle, DX_PLAYTYPE_BACK, true);
}

int SoundManager::PlaySeLoop(SoundManager::SeType type)
{
	if (isPaused_) return -1;

	auto it = ses_.find(type);
	if (it == ses_.end()) return -1;

	const int handle = PickHandle(it->second.handles);
	std::erase_if(playingSe3Ds_, [handle](const PlayingSe3D& se) { return se.handle == handle; });

	ChangePanSoundMem(0, handle);
	ChangeVolumeSoundMem(static_cast<int>(it->second.volume * seVolumeRate_), handle);
	PlaySoundMem(handle, DX_PLAYTYPE_LOOP, true);
	return handle;
}

int SoundManager::PlaySe3D(SoundManager::SeType type, const Vector3& pos)
{
	if (isPaused_) return -1;

	//読み込めていない場合は鳴らさない
	auto it = ses_.find(type);
	if (it == ses_.end()) return -1;

	//聞こえない距離なら鳴らさない(近くの音の複製を取らないように)
	const float maxDistance = it->second.maxDistance;
	if (maxDistance > 0.0f && (pos - listenerPos_).Length() >= maxDistance) return -1;

	auto& handles = it->second.handles;

	//空いている複製を使う(同じ種類に複数のファイルがあればランダム)
	const int handle = PickHandle(handles);

	//鳴らし直す複製の古い分を一覧から外す
	std::erase_if(playingSe3Ds_, [handle](const PlayingSe3D& se) { return se.handle == handle; });

	//音量と左右は同じフレームのUpdateで付ける
	ChangePanSoundMem(0, handle);
	ChangeVolumeSoundMem(0, handle);
	PlaySoundMem(handle, DX_PLAYTYPE_BACK, true);

	PlayingSe3D se;
	se.handle = handle;
	se.pos = pos;
	se.type = type;
	playingSe3Ds_.push_back(se);

	return handle;
}

void SoundManager::SetListener(const Vector3& pos, const Vector3& right)
{
	listenerPos_ = pos;
	listenerRight_ = right;
}

std::vector<SoundManager::Se3DDebugInfo> SoundManager::GetSe3DDebugInfos() const
{
	std::vector<Se3DDebugInfo> infos;
	for (const auto& se : playingSe3Ds_)
	{
		Se3DDebugInfo info;
		info.type = se.type;
		info.pos = se.pos;
		auto it = ses_.find(se.type);
		if (it != ses_.end())
		{
			info.minDistance = it->second.minDistance;
			info.maxDistance = it->second.maxDistance;
		}
		info.volume = GetVolumeSoundMem2(se.handle);
		info.pan = GetPanSoundMem(se.handle);
		infos.push_back(info);
	}
	return infos;
}

void SoundManager::PlayVoice(SoundManager::VoiceType type)
{
	if (isPaused_) return;

	auto it = voices_.find(type);
	if (it == voices_.end()) return;
	Voice& voice = it->second;

	//同じ声を続けて鳴らしすぎない
	const int now = GetNowCount();
	if (voice.hasPlayed && now - voice.lastPlayTime < voice.intervalMs) return;

	//鳴っている声があれば、割り込める声だけ止めて鳴らす
	if (currentVoiceHandle_ != -1 && CheckSoundMem(currentVoiceHandle_) == kPlaying)
	{
		if (!voice.isInterrupt) return;
		StopSoundMem(currentVoiceHandle_);
	}

	const int handle = voice.handles[voice.nextIndex];
	voice.nextIndex = (voice.nextIndex + 1) % voice.handles.size();
	voice.lastPlayTime = now;
	voice.hasPlayed = true;

	ChangeVolumeSoundMem(static_cast<int>(voice.volume * seVolumeRate_), handle);
	PlaySoundMem(handle, DX_PLAYTYPE_BACK, true);
	currentVoiceHandle_ = handle;
}

void SoundManager::StopSe(SoundManager::SeType type)
{
	auto it = ses_.find(type);
	if (it == ses_.end()) return;

	for (int handle : it->second.handles)
	{
		StopSoundMem(handle);
	}
}

void SoundManager::StopSeHandle(int handle)
{
	if (handle == -1) return;

	StopSoundMem(handle);
	std::erase_if(playingSe3Ds_, [handle](const PlayingSe3D& se) { return se.handle == handle; });
}

void SoundManager::StopAllSe()
{
	for (auto& se : ses_)
	{
		for (int handle : se.second.handles)
		{
			StopSoundMem(handle);
		}
	}
	if (currentVoiceHandle_ != -1) StopSoundMem(currentVoiceHandle_);
	currentVoiceHandle_ = -1;
	pausedSeHandles_.clear();
	playingSe3Ds_.clear();
}

void SoundManager::PauseAll()
{
	if (isPaused_) return;
	isPaused_ = true;

	StopBgmSound();

	//鳴っているSEを覚えて止める
	pausedSeHandles_.clear();
	for (auto& se : ses_)
	{
		for (int handle : se.second.handles)
		{
			if (CheckSoundMem(handle) != kPlaying) continue;
			pausedSeHandles_.push_back(handle);
			StopSoundMem(handle);
		}
	}

	//鳴っている声も止める
	if (currentVoiceHandle_ != -1 && CheckSoundMem(currentVoiceHandle_) == kPlaying)
	{
		pausedSeHandles_.push_back(currentVoiceHandle_);
		StopSoundMem(currentVoiceHandle_);
	}
}

void SoundManager::ResumeAll()
{
	if (!isPaused_) return;
	isPaused_ = false;

	//止めた位置から再生
	if (isBgmPlaying_)
	{
		PlaySoundMem(bgms_[currentBgm_].handle, DX_PLAYTYPE_LOOP, false);
		if (hasSubBgm_) PlaySoundMem(bgms_[subBgm_].handle, DX_PLAYTYPE_LOOP, false);
	}

	for (int handle : pausedSeHandles_)
	{
		PlaySoundMem(handle, DX_PLAYTYPE_BACK, false);
	}
	pausedSeHandles_.clear();
}

void SoundManager::SetBgmVolume(float rate)
{
	bgmVolumeRate_ = std::clamp(rate, 0.0f, 1.0f);
	ApplyBgmVolume();
}

void SoundManager::SetSeVolume(float rate)
{
	seVolumeRate_ = std::clamp(rate, 0.0f, 1.0f);
}

void SoundManager::Release()
{
	StopBgm();
	StopAllSe();

	for (auto& bgm : bgms_)
	{
		DeleteSoundMem(bgm.second.handle);
	}
	for (auto& se : ses_)
	{
		for (int handle : se.second.handles)
		{
			DeleteSoundMem(handle);
		}
	}

	for (auto& voice : voices_)
	{
		for (int handle : voice.second.handles)
		{
			DeleteSoundMem(handle);
		}
	}

	bgms_.clear();
	ses_.clear();
	voices_.clear();
	currentVoiceHandle_ = -1;
}

void SoundManager::StartBgm(SoundManager::BgmType type, bool hasSub, SoundManager::BgmType subType)
{
	//前のBGMを止める
	StopBgmSound();
	isBgmPlaying_ = false;
	hasSubBgm_ = false;

	//読み込めていない場合は無音のままにする
	auto it = bgms_.find(type);
	if (it == bgms_.end())
	{
		fadeState_ = FadeState::None;
		fadeRate_ = 1.0f;
		return;
	}

	currentBgm_ = type;
	isBgmPlaying_ = true;
	hasSubBgm_ = hasSub && bgms_.count(subType) > 0;
	subBgm_ = subType;
	subBgmRate_ = isSubBgmActive_ ? 1.0f : 0.0f;

	//フェードインで始める
	fadeRate_ = 0.0f;
	fadeState_ = FadeState::FadeIn;
	ApplyBgmVolume();

	//一時停止中は再開まで鳴らさない
	if (!isPaused_)
	{
		PlaySoundMem(it->second.handle, DX_PLAYTYPE_LOOP, true);
		if (hasSubBgm_) PlaySoundMem(bgms_[subBgm_].handle, DX_PLAYTYPE_LOOP, true);
	}
}

void SoundManager::ApplyBgmVolume()
{
	if (!isBgmPlaying_) return;

	//2曲のときは割合で分け合う
	const float baseRate = bgmVolumeRate_ * fadeRate_;
	const float mainRate = hasSubBgm_ ? 1.0f - subBgmRate_ : 1.0f;

	const Bgm& bgm = bgms_[currentBgm_];
	ChangeVolumeSoundMem(static_cast<int>(bgm.volume * baseRate * mainRate), bgm.handle);

	if (hasSubBgm_)
	{
		const Bgm& sub = bgms_[subBgm_];
		ChangeVolumeSoundMem(static_cast<int>(sub.volume * baseRate * subBgmRate_), sub.handle);
	}
}
