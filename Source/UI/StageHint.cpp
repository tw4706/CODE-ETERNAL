#include "StageHint.h"
#include "ButtonIcon.h"
#include "Game.h"
#include <DxLib.h>
#include <algorithm>
#include <cassert>

namespace
{
	//フォントの大きさと太さ
	constexpr int kLabelFontSize = 22;
	constexpr int kButtonFontSize = 18;
	constexpr int kNoteFontSize = 16;
	constexpr int kHeadFontSize = 14;
	constexpr int kPromptFontSize = 30;
	constexpr int kFontThick = 3;

	//左上の一覧の位置と余白
	constexpr int kListLeft = 40;
	constexpr int kListTop = 40;
	constexpr int kPaddingX = 16;
	constexpr int kPaddingY = 12;

	//見出しの高さ、1行の高さ、補足の行の高さ
	constexpr int kHeadHeight = 22;
	constexpr int kRowHeight = 38;
	constexpr int kNoteHeight = 26;

	//ボタンと名前の間
	constexpr int kLabelSpace = 10;

	//パネルの背景の濃さと左の色の帯の太さ
	constexpr int kBackAlpha = 150;
	constexpr int kAccentWidth = 4;

	//中央の大きなボタンの高さと、後ろの帯
	constexpr int kPromptCenterY = 470;
	constexpr int kPromptShadeHalfHeight = 30;
	constexpr int kPromptShadeExtend = 80;
	constexpr int kPromptShadeAlpha = 140;

	//出るときと消えるときにかける時間
	constexpr float kFadeTime = 0.2f;

	//クリアしてから消し始めるまでの時間
	constexpr float kClearShowTime = 0.8f;

	const unsigned int kAccentColor = GetColor(200, 60, 50);
	const unsigned int kClearColor = GetColor(110, 210, 130);
	const unsigned int kNoteColor = GetColor(190, 190, 180);

	/// <summary>
	/// 文字の幅
	/// </summary>
	int TextWidth(const std::wstring& text, int font)
	{
		return GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), font);
	}
}

StageHint::ClearType StageHint::ToClearType(const std::string& name)
{
	if (name.empty() || name == "Leave") return ClearType::Leave;
	if (name == "Disguise") return ClearType::Disguise;
	if (name == "Kill") return ClearType::Kill;

	//書き間違いに気付けるよう止める
	assert(false && "ClearはLeave/Disguise/Killで書いてください");
	return ClearType::Leave;
}

void StageHint::Init()
{
	labelFont_.Create(kLabelFontSize, kFontThick);
	buttonFont_.Create(kButtonFontSize, kFontThick, GameFont::kLatin);
	noteFont_.Create(kNoteFontSize, kFontThick);
	headFont_.Create(kHeadFontSize, kFontThick, GameFont::kLatin);
	promptFont_.Create(kPromptFontSize, kFontThick);
}

void StageHint::SetZones(std::vector<Zone> zones)
{
	zones_ = std::move(zones);
	current_ = -1;
	alpha_ = 0.0f;
	clearTimer_ = 0.0f;
	isPromptActive_ = false;
}

void StageHint::Update(const Vector3& playerPos, bool isDisguising, const std::vector<Vector3>& enemyPositions, float deltaTime)
{
	const float step = deltaTime / kFadeTime;

	//クリアを見せてから消す
	if (clearTimer_ > 0.0f)
	{
		clearTimer_ -= deltaTime;
		return;
	}

	//クリアしたら少し見せる
	if (current_ >= 0 && !zones_[current_].isCleared && IsClearMet(zones_[current_], isDisguising, enemyPositions))
	{
		zones_[current_].isCleared = true;
		clearTimer_ = kClearShowTime;
		return;
	}

	//範囲が変わったら、消えきってから切り替える
	const int inside = FindZone(playerPos);
	if (inside != current_)
	{
		alpha_ = (std::max)(alpha_ - step, 0.0f);
		if (alpha_ > 0.0f) return;
		current_ = inside;
		return;
	}

	//範囲にいる間は出し続ける
	if (current_ >= 0) alpha_ = (std::min)(alpha_ + step, 1.0f);
}

void StageHint::ShowPrompt(const std::wstring& button, const std::wstring& action)
{
	promptButton_ = button;
	promptAction_ = action;
	isPromptActive_ = true;
}

void StageHint::Draw() const
{
	if (current_ >= 0 && alpha_ > 0.0f) DrawList(zones_[current_], alpha_);
	if (isPromptActive_) DrawPrompt();
}

void StageHint::DrawList(const Zone& zone, float alphaRate) const
{
	const int itemNum = static_cast<int>((std::min)(zone.buttons.size(), zone.actions.size()));
	if (itemNum == 0) return;

	const int labelFont = labelFont_.Get();
	const int buttonFont = buttonFont_.Get();
	const int noteFont = noteFont_.Get();

	//一番長い行に合わせてパネルの幅を決める
	int contentWidth = zone.note.empty() ? 0 : TextWidth(zone.note, noteFont);
	for (int i = 0; i < itemNum; ++i)
	{
		const int rowWidth = ButtonIcon::GetWidth(zone.buttons[i], buttonFont) + kLabelSpace + TextWidth(zone.actions[i], labelFont);
		contentWidth = (std::max)(contentWidth, rowWidth);
	}
	const int width = contentWidth + kPaddingX * 2;
	const int height = kPaddingY * 2 + kHeadHeight + itemNum * kRowHeight + (zone.note.empty() ? 0 : kNoteHeight);
	const int alpha = static_cast<int>(255 * alphaRate);

	//背景と左の色の帯
	const unsigned int accent = zone.isCleared ? kClearColor : kAccentColor;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kBackAlpha * alphaRate));
	DrawBox(kListLeft, kListTop, kListLeft + width, kListTop + height, Game::BlackColor(), true);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(kListLeft, kListTop, kListLeft + kAccentWidth, kListTop + height, accent, true);

	//見出し
	const int x = kListLeft + kPaddingX;
	int y = kListTop + kPaddingY;
	DrawStringToHandle(x, y, zone.isCleared ? L"CLEAR" : L"CONTROLS", accent, headFont_.Get());
	y += kHeadHeight;

	//ボタンと行動の名前を1行ずつ
	const unsigned int labelColor = zone.isCleared ? kClearColor : Game::WhiteColor();
	for (int i = 0; i < itemNum; ++i)
	{
		const int centerY = y + kRowHeight / 2;
		ButtonIcon::Draw(x, centerY, zone.buttons[i], alpha, buttonFont, kButtonFontSize);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		const int labelX = x + ButtonIcon::GetWidth(zone.buttons[i], buttonFont) + kLabelSpace;
		DrawStringToHandle(labelX, centerY - kLabelFontSize / 2, zone.actions[i].c_str(), labelColor, labelFont);
		y += kRowHeight;
	}

	//補足
	if (!zone.note.empty())
	{
		DrawStringToHandle(x, y + (kNoteHeight - kNoteFontSize) / 2, zone.note.c_str(), kNoteColor, noteFont);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void StageHint::DrawPrompt() const
{
	const int buttonFont = buttonFont_.Get();
	const int promptFont = promptFont_.Get();
	const int totalWidth = ButtonIcon::GetWidth(promptButton_, buttonFont) + kLabelSpace + TextWidth(promptAction_, promptFont);
	const int left = (Game::kScreenWidth - totalWidth) / 2;

	//後ろの帯
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kPromptShadeAlpha);
	DrawBox(left - kPromptShadeExtend, kPromptCenterY - kPromptShadeHalfHeight,
		left + totalWidth + kPromptShadeExtend, kPromptCenterY + kPromptShadeHalfHeight, Game::BlackColor(), true);

	ButtonIcon::Draw(left, kPromptCenterY, promptButton_, 255, buttonFont, kButtonFontSize, ButtonIcon::Style::Solid);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	const int labelX = left + ButtonIcon::GetWidth(promptButton_, buttonFont) + kLabelSpace;
	DrawStringToHandle(labelX, kPromptCenterY - kPromptFontSize / 2, promptAction_.c_str(), Game::WhiteColor(), promptFont, Game::BlackColor());
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

int StageHint::FindZone(const Vector3& pos) const
{
	for (size_t i = 0; i < zones_.size(); ++i)
	{
		if (zones_[i].isCleared) continue;
		if (IsInside(zones_[i], pos)) return static_cast<int>(i);
	}
	return -1;
}

bool StageHint::IsInside(const Zone& zone, const Vector3& pos)
{
	return pos.x >= zone.min.x && pos.x <= zone.max.x &&
		pos.z >= zone.min.z && pos.z <= zone.max.z;
}

bool StageHint::IsClearMet(const Zone& zone, bool isDisguising, const std::vector<Vector3>& enemyPositions) const
{
	switch (zone.clearType)
	{
	case ClearType::Disguise:
		return isDisguising;

	case ClearType::Kill:
		for (const Vector3& pos : enemyPositions)
		{
			if (IsInside(zone, pos)) return false;
		}
		return true;

	case ClearType::Leave:
	default:
		//範囲から出れば切り替わるので、クリアにはしない
		return false;
	}
}
