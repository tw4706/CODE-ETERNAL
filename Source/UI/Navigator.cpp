#include "Navigator.h"
#include "Game.h"
#include "SoundManager.h"
#include <DxLib.h>
#include <algorithm>

namespace
{
	//名前の札
	const wchar_t* const kName = L"OPERATOR";

	//開始と範囲のきっかけの名前
	const char* const kStartTrigger = "Start";
	const char* const kZoneTrigger = "Zone";

	//フォントの大きさと太さ
	constexpr int kTextFontSize = 24;
	constexpr int kNameFontSize = 16;
	constexpr int kFontThick = 3;

	//行の間隔
	constexpr int kLineHeight = 34;

	//パネルの幅と下端
	constexpr int kPanelWidth = 760;
	constexpr int kPanelBottom = 690;
	constexpr int kPaddingX = 24;
	constexpr int kPaddingY = 12;
	constexpr int kNameHeight = 22;

	//パネルの左の色の帯の太さ
	constexpr int kAccentWidth = 4;

	//背景の濃さ
	constexpr int kBackAlpha = 160;

	//1秒に出す文字数
	constexpr float kTypeSpeed = 22.0f;

	//出し終わってから消し始めるまでの時間
	constexpr float kHoldTime = 1.6f;

	//声が無いときに1文字ごとに足す表示時間
	constexpr float kHoldPerChar = 0.08f;

	//出るときと消えるときにかける時間
	constexpr float kFadeInTime = 0.15f;
	constexpr float kFadeOutTime = 0.3f;

	//出始めにちらつかせる割合(alphaがこれより小さい間)と、ちらついたときの濃さ
	constexpr float kFlickerRate = 0.8f;
	constexpr float kFlickerDim = 0.3f;

	//次のセリフが待っているときに消し始めを早める倍率
	constexpr float kHoldSkipRate = 2.0f;

	//声の音量(0から255)
	constexpr int kVoiceVolume = 240;

	//DxLibで音が鳴っている状態
	constexpr int kPlaying = 1;

	/// <summary>
	/// 範囲に入っているか
	/// </summary>
	bool IsInside(const Navigator::Line& line, const Vector3& pos)
	{
		return pos.x >= line.min.x && pos.x <= line.max.x && pos.z >= line.min.z && pos.z <= line.max.z;
	}

	/// <summary>
	/// 改行を除いた文字数
	/// </summary>
	int CountChars(const std::wstring& text)
	{
		return static_cast<int>(std::count_if(text.begin(), text.end(), [](wchar_t ch) { return ch != L'\n'; }));
	}
}

Navigator::~Navigator()
{
	Release();
}

void Navigator::Init()
{
	textFont_.Create(kTextFontSize, kFontThick);
	nameFont_.Create(kNameFontSize, kFontThick, GameFont::kLatin);
}

void Navigator::SetLines(std::vector<Line> lines)
{
	Release();
	lines_ = std::move(lines);
	isPlayed_.assign(lines_.size(), false);
	for (const Line& line : lines_)
	{
		voiceHandles_.push_back(line.voicePath.empty() ? -1 : LoadSoundMem(line.voicePath.c_str()));
	}
}

void Navigator::Start()
{
	for (int i = 0; i < static_cast<int>(lines_.size()); ++i)
	{
		if (lines_[i].trigger != kStartTrigger || isPlayed_[i]) continue;
		isPlayed_[i] = true;
		pendings_.push_back({ i, lines_[i].delay });
	}
}

void Navigator::PlayEvent(const std::string& trigger)
{
	for (int i = 0; i < static_cast<int>(lines_.size()); ++i)
	{
		if (lines_[i].trigger != trigger || isPlayed_[i]) continue;
		isPlayed_[i] = true;
		Begin(i);
		return;
	}
}

void Navigator::Skip()
{
	//何も出ていないときと、消えていく途中は送らない
	if (current_ < 0 || isClosing_) return;

	//出始めは送らない(連打で読む前のセリフまで飛ばさないように)
	if (alpha_ < 1.0f) return;

	//文字送りの途中なら、全文を出す
	const float charNum = static_cast<float>(CountChars(lines_[current_].text));
	if (typedNum_ < charNum)
	{
		typedNum_ = charNum;
		return;
	}

	//出し終わっていたら、声を止めて消し始める(消え終わると次のセリフが始まる)
	if (voiceHandles_[current_] != -1) StopSoundMem(voiceHandles_[current_]);
	isClosing_ = true;
}

void Navigator::Update(const Vector3& playerPos, float deltaTime)
{
	//範囲に初めて入ったセリフを予約する
	for (int i = 0; i < static_cast<int>(lines_.size()); ++i)
	{
		if (lines_[i].trigger != kZoneTrigger || isPlayed_[i]) continue;
		if (!IsInside(lines_[i], playerPos)) continue;
		isPlayed_[i] = true;
		pendings_.push_back({ i, lines_[i].delay });
	}

	//待ち時間が過ぎたら順番待ちに並べる
	for (Pending& pending : pendings_)
	{
		pending.timer -= deltaTime;
		if (pending.timer <= 0.0f) queue_.push_back(pending.index);
	}
	std::erase_if(pendings_, [](const Pending& pending) { return pending.timer <= 0.0f; });

	if (current_ < 0)
	{
		if (queue_.empty()) return;
		Begin(queue_.front());
		queue_.erase(queue_.begin());
	}

	//消えていく途中
	if (isClosing_)
	{
		alpha_ -= deltaTime / kFadeOutTime;
		if (alpha_ <= 0.0f)
		{
			alpha_ = 0.0f;
			current_ = -1;
		}
		return;
	}

	alpha_ = (std::min)(alpha_ + deltaTime / kFadeInTime, 1.0f);

	//文字送り
	const int charNum = CountChars(lines_[current_].text);
	typedNum_ = (std::min)(typedNum_ + kTypeSpeed * deltaTime, static_cast<float>(charNum));
	if (typedNum_ < charNum || IsVoicePlaying()) return;

	//声が無いときは長い文ほど長く見せる
	const float holdTime = voiceHandles_[current_] == -1 ? kHoldTime + charNum * kHoldPerChar : kHoldTime;

	//次のセリフが待っていたら早めに切り替える
	holdTimer_ += queue_.empty() ? deltaTime : deltaTime * kHoldSkipRate;
	if (holdTimer_ >= holdTime) isClosing_ = true;
}

void Navigator::Draw() const
{
	if (current_ < 0 || alpha_ <= 0.0f) return;

	const std::wstring& text = lines_[current_].text;

	//出ている文字までを行に分ける
	std::vector<std::wstring> rows(1);
	int count = 0;
	const int typedNum = static_cast<int>(typedNum_);
	for (wchar_t ch : text)
	{
		if (ch == L'\n')
		{
			rows.emplace_back();
			continue;
		}
		if (count >= typedNum) continue;
		rows.back() += ch;
		count++;
	}

	//行の数は全文で決めて、文字送りでパネルが伸び縮みしないようにする
	const int rowNum = static_cast<int>(std::count(text.begin(), text.end(), L'\n')) + 1;
	const int height = kNameHeight + rowNum * kLineHeight + kPaddingY * 2;
	const int left = (Game::kScreenWidth - kPanelWidth) / 2;
	const int top = kPanelBottom - height;

	//出始めは通信がつながるようにちらつかせる
	float rate = alpha_;
	if (!isClosing_ && alpha_ < kFlickerRate && GetRand(1) == 0) rate *= kFlickerDim;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kBackAlpha * rate));
	DrawBox(left, top, left + kPanelWidth, top + height, Game::BlackColor(), true);

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	DrawBox(left, top, left + kAccentWidth, top + height, GetColor(200, 60, 50), true);
	DrawStringToHandle(left + kPaddingX, top + kPaddingY, kName, GetColor(200, 60, 50), nameFont_.Get());

	int y = top + kPaddingY + kNameHeight;
	for (const std::wstring& row : rows)
	{
		DrawStringToHandle(left + kPaddingX, y, row.c_str(), Game::WhiteColor(), textFont_.Get());
		y += kLineHeight;
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void Navigator::Begin(int index)
{
	//前の声が残っていたら止める
	if (current_ >= 0 && voiceHandles_[current_] != -1) StopSoundMem(voiceHandles_[current_]);

	current_ = index;
	typedNum_ = 0.0f;
	holdTimer_ = 0.0f;
	alpha_ = 0.0f;
	isClosing_ = false;

	const int handle = voiceHandles_[current_];
	if (handle == -1) return;
	ChangeVolumeSoundMem(static_cast<int>(kVoiceVolume * SoundManager::GetInstance().GetSeVolumeRate()), handle);
	PlaySoundMem(handle, DX_PLAYTYPE_BACK, true);
}

void Navigator::Release()
{
	for (int handle : voiceHandles_)
	{
		if (handle != -1) DeleteSoundMem(handle);
	}
	voiceHandles_.clear();
	lines_.clear();
	isPlayed_.clear();
	pendings_.clear();
	queue_.clear();
	current_ = -1;
}

bool Navigator::IsTalking() const
{
	if (!pendings_.empty() || !queue_.empty()) return true;
	if (current_ < 0 || isClosing_) return false;

	//文字が出終わって声も止まったら、話し終わりとする
	return typedNum_ < CountChars(lines_[current_].text) || IsVoicePlaying();
}

bool Navigator::IsVoicePlaying() const
{
	const int handle = voiceHandles_[current_];
	return handle != -1 && CheckSoundMem(handle) == kPlaying;
}
