#include "SaveData.h"
#include <algorithm>
#include <fstream>

namespace
{
	//セーブファイルのパス
	const wchar_t* const kSaveFilePath = L"data/save.dat";

	//セーブファイルの目印
	constexpr int kSaveMagic = 0x57323653;

	//セーブデータのバージョン
	constexpr int kSaveVersion = 3;

	//最後に遊んだステージが入る前のバージョン
	constexpr int kNoLastStageVersion = 2;

	//設定が入る前のバージョン
	constexpr int kNoSettingVersion = 1;

	//ステージのIdの長さの上限(壊れたファイルで大きな領域を取らないため)
	constexpr int kMaxStageIdLength = 64;

	/// <summary>
	/// 値をそのままのバイト列で書き込む
	/// </summary>
	template<typename T>
	void WriteValue(std::ofstream& file, const T& value)
	{
		file.write(reinterpret_cast<const char*>(&value), sizeof(value));
	}

	/// <summary>
	/// 値をそのままのバイト列で読み込む
	/// </summary>
	template<typename T>
	void ReadValue(std::ifstream& file, T& value)
	{
		file.read(reinterpret_cast<char*>(&value), sizeof(value));
	}
}

SaveData::SaveData()
{
}

SaveData::~SaveData()
{
}

bool SaveData::Load()
{
	std::ifstream file(kSaveFilePath, std::ios::binary);
	if (!file) return false;

	//目印とバージョンが違うファイルは読まない
	int magic = 0;
	int version = 0;
	ReadValue(file, magic);
	ReadValue(file, version);
	if (!file || magic != kSaveMagic) return false;
	if (version != kSaveVersion && version != kNoLastStageVersion && version != kNoSettingVersion) return false;

	//途中で失敗しても今の値を壊さないように一度ローカルに読む
	int highScore = 0;
	int sensivirityX = cameraSensitivityX_;
	int sensivirityY = cameraSensitivityY_;
	int aimAssistLevel = aimAssistLevel_;

	ReadValue(file, highScore);
	ReadValue(file, sensivirityX);
	ReadValue(file, sensivirityY);
	ReadValue(file, aimAssistLevel);

	//最後に遊んだステージは「長さ→文字」の順に入っている
	std::string lastStageId;
	if (version >= kSaveVersion)
	{
		int length = 0;
		ReadValue(file, length);
		if (!file || length < 0 || length > kMaxStageIdLength) return false;

		lastStageId.resize(length);
		file.read(lastStageId.data(), length);
	}

	if (!file) return false;

	lastStageId_ = lastStageId;

	highScore_ = highScore;

	//設定は範囲の中に収める
	cameraSensitivityX_ = std::clamp(sensivirityX, kMinCameraSensitivity, kMaxCameraSensitivity);
	cameraSensitivityY_ = std::clamp(sensivirityY, kMinCameraSensitivity, kMaxCameraSensitivity);
	aimAssistLevel_ = std::clamp(aimAssistLevel, 0, kMaxAimAssistLevel);

	return true;
}

bool SaveData::Save()
{
	std::ofstream file(kSaveFilePath, std::ios::binary);
	if (!file) return false;

	//Load と同じ順番で書く
	WriteValue(file, kSaveMagic);
	WriteValue(file, kSaveVersion);
	WriteValue(file, highScore_);
	WriteValue(file, cameraSensitivityX_);
	WriteValue(file, cameraSensitivityY_);
	WriteValue(file, aimAssistLevel_);

	//文字列はそのまま書けないので長さを先に書く
	const int length = static_cast<int>(lastStageId_.size());
	WriteValue(file, length);
	file.write(lastStageId_.data(), length);

	return static_cast<bool>(file);
}

void SaveData::UpdateHighScore(int score)
{
	//ハイスコアより高い場合は更新する
	if (highScore_ < score)
	{
		highScore_ = score;
	}
}
