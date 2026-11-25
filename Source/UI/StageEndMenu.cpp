#include "StageEndMenu.h"
#include "MenuCursor.h"
#include"Game.h"
#include "Input.h"
#include "SoundManager.h"
#include <DxLib.h>
#include <algorithm>

namespace
{
	//終わったあとの表示のフォントの大きさと太さ
	constexpr int kEndTitleFontSize = 72;
	constexpr int kEndTextFontSize = 32;
	constexpr int kEndFontThick = 3;

	//終わったあとの見出しと項目の位置
	constexpr int kEndTitleY = 200;
	constexpr int kEndMenuX = 560;
	constexpr int kEndMenuY = 400;
	constexpr int kEndMenuInterval = 50;

	//選んでいない項目の色
	const unsigned int kUnselectedColor = GetColor(130, 130, 130);

	//ステルスで終わってから項目を出すまでの時間
	constexpr float kEndMenuTime = 1.0f;

	//終わったあとの見出しが出きるまでの時間
	constexpr float kEndTitleFadeTime = 0.5f;

	//終わったあとの背景の暗さ
	constexpr int kEndBackAlpha = 150;

	//終わったあとの項目(0:リトライ 1:ステージ選択)
	const wchar_t* const kEndMenuNames[] = { L"リトライ", L"ステージ選択" };
	constexpr int kEndMenuNum = static_cast<int>(std::size(kEndMenuNames));
}

void StageEndMenu::Init()
{
	//終わったあとの表示のフォント
	titleFont_.Create(kEndTitleFontSize, kEndFontThick, GameFont::kLatin);
	textFont_.Create(kEndTextFontSize, kEndFontThick);
	cursorBar_.Init();
}

void StageEndMenu::Open(Type type, bool hasMenu)
{
	type_ = type;
	time_ = 0.0f;
	cursor_ = 0;
	cursorBar_.Reset();

	isOpen_ = true;
	hasMenu_ = hasMenu;
}

void StageEndMenu::Close()
{
	isOpen_ = false;
}

StageEndMenu::Choice StageEndMenu::Update(float deltaTime)
{	
	time_ += deltaTime;

	//メニューが出ていないなら何もしない
	if (!hasMenu_)return Choice::None;

	//待ち時間がまだなら何もしない
	if (time_ < kEndMenuTime) return Choice::None;

	cursor_ = MoveMenuCursor(cursor_, kEndMenuNum);

	//いちばん長い項目の中央に合わせる
	int maxWidth = 0;
	for (const wchar_t* name : kEndMenuNames)
	{
		maxWidth = (std::max)(maxWidth, GetDrawStringWidthToHandle(name, static_cast<int>(wcslen(name)), textFont_.Get()));
	}
	const float centerY = static_cast<float>(kEndMenuY + kEndMenuInterval * cursor_ + kEndTextFontSize / 2);
	cursorBar_.SetTarget(kEndMenuX + maxWidth * 0.5f, centerY);
	cursorBar_.Update();

	const Input& input = Input::GetInstance();
	if (!input.IsTriggered("next")) return Choice::None;

	//決定ボタンの音を鳴らす
	SoundManager::GetInstance().PlaySe(SoundManager::SeType::Decide);

	//選択肢によって遷移先を変更
	if (cursor_ == 0)
	{
		return Choice::Retry;
	}
	else
	{
		return Choice::StageSelect;
	}
}

void StageEndMenu::Draw() const
{
	//終わったあとだけ出す
	const bool isEnd = isOpen_;
	if (!isEnd) return;

	//背景を だんだん 暗くする
	const float rate = (std::min)(1.0f, time_ / kEndTitleFadeTime);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kEndBackAlpha * rate));
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), true);

	//見出し
	const bool isClear = type_ == Type::Clear;
	const wchar_t* title = isClear ? L"STAGE CLEAR" : L"GAME OVER";
	const unsigned int titleColor = isClear ? Game::YellowColor() : Game::RedColor();
	const int titleWidth = GetDrawStringWidthToHandle(title, static_cast<int>(wcslen(title)), titleFont_.Get());
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	DrawStringToHandle((Game::kScreenWidth - titleWidth) / 2, kEndTitleY, title, titleColor, titleFont_.Get());
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//項目の表示
	if (!hasMenu_ || time_ < kEndMenuTime) return;

	cursorBar_.Draw();

	for (int i = 0; i < kEndMenuNum; ++i)
	{
		const int y = kEndMenuY + kEndMenuInterval * i;
		const unsigned int color = (i == cursor_) ? Game::WhiteColor() : kUnselectedColor;
		DrawStringToHandle(kEndMenuX, y, kEndMenuNames[i], color, textFont_.Get());
	}
}
