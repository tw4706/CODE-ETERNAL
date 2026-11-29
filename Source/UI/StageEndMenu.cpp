#include "StageEndMenu.h"
#include "MenuCursor.h"
#include"Game.h"
#include "Input.h"
#include "SoundManager.h"
#include <DxLib.h>
#include <algorithm>

namespace
{
	//終わったあとの見出しの画像
	const wchar_t* const kClearImagePath = L"data/UI/EndClear.png";
	const wchar_t* const kGameOverImagePath = L"data/UI/EndGameOver.png";

	//見出しの画像の拡大率(画像は表示する大きさで作ってあるので等倍。拡大するとガビガビになる)
	constexpr double kEndTitleScale = 1.0;

	//終わったあとの項目のフォントの大きさと太さ
	constexpr int kEndTextFontSize = 32;
	constexpr int kEndFontThick = 3;

	//終わったあとの見出しの画像の中心の高さと、項目の位置
	constexpr int kEndTitleCenterY = 236;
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

StageEndMenu::~StageEndMenu()
{
	if (clearHandle_ != -1) DeleteGraph(clearHandle_);
	if (gameOverHandle_ != -1) DeleteGraph(gameOverHandle_);
}

void StageEndMenu::Init()
{
	//終わったあとの項目のフォント
	textFont_.Create(kEndTextFontSize, kEndFontThick);

	//見出しの画像は最初の1回だけ読み込む
	if (clearHandle_ == -1) clearHandle_ = LoadGraph(kClearImagePath);
	if (gameOverHandle_ == -1) gameOverHandle_ = LoadGraph(kGameOverImagePath);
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

	//項目は画面の真ん中にそろえているので、カーソルも画面の真ん中に合わせる
	const float centerY = static_cast<float>(kEndMenuY + kEndMenuInterval * cursor_ + kEndTextFontSize / 2);
	cursorBar_.SetTarget(Game::kScreenWidth * 0.5f, centerY);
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

	//見出し(ステージクリアかゲームオーバーの画像を、画面の真ん中に出す)
	const int titleHandle = (type_ == Type::Clear) ? clearHandle_ : gameOverHandle_;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	DrawRotaGraph(Game::kScreenWidth / 2, kEndTitleCenterY, kEndTitleScale, 0.0, titleHandle, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//項目の表示
	if (!hasMenu_ || time_ < kEndMenuTime) return;

	cursorBar_.Draw();

	for (int i = 0; i < kEndMenuNum; ++i)
	{
		const int y = kEndMenuY + kEndMenuInterval * i;
		const unsigned int color = (i == cursor_) ? Game::WhiteColor() : kUnselectedColor;
		//項目ごとに幅を測って、画面の真ん中にそろえる
		const int width = GetDrawStringWidthToHandle(kEndMenuNames[i], static_cast<int>(wcslen(kEndMenuNames[i])), textFont_.Get());
		DrawStringToHandle((Game::kScreenWidth - width) / 2, y, kEndMenuNames[i], color, textFont_.Get());
	}
}
