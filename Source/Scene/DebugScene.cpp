#include "DebugScene.h"
#include "MenuCursor.h"
#include "SceneManager.h"
#include "Game/GameScene.h"
#include "Game.h"
#include "Input.h"
#include "SaveData.h"
#include <DxLib.h>
#include <memory>

namespace
{
	//ステージ一覧のCSVのパス
	const wchar_t* const kStageListPath = L"data/CSV/StageList.csv";

	//一覧を描き始める位置
	constexpr int kMenuX = 100;
	constexpr int kMenuY = 120;

	//項目同士の縦の間隔
	constexpr int kMenuInterval = 40;

	//カーソルを項目の左にずらす量
	constexpr int kCursorOffsetX = 30;

	//セーブデータの情報を描き始める位置
	constexpr int kSaveInfoY = 50;

	//セーブデータの情報の行の間隔
	constexpr int kSaveInfoInterval = 20;
}

DebugScene::DebugScene(SceneManager& sceneManager) :
	Scene(sceneManager)
{
}

DebugScene::~DebugScene()
{
}

void DebugScene::Init()
{
	cursor_ = 0;
	nextScene_ = nullptr;

	//ステージの一覧を読み込む
	stages_ = LoadStageList(kStageListPath);

	//真っ暗からフェードインする
	fade_.StartFadeIn();
}

void DebugScene::Update()
{
	fade_.Update();

	//真っ暗になったら選んだシーンに進む
	if (fade_.IsFadeOutEnd())
	{
		sceneManager_.ChangeScene(nextScene_);
		return;
	}

	//フェード中は操作できない
	if (fade_.IsFading()) return;

	const Input& input = Input::GetInstance();
	const int itemNum = GetItemNum();

	//上下でカーソルを動かす
	cursor_ = MoveMenuCursor(cursor_, itemNum);

	//決定したらフェードアウトを始める
	if (input.IsTriggered("next"))
	{
		nextScene_ = std::make_shared<GameScene>(sceneManager_, stages_[cursor_]);

		fade_.StartFadeOut();
	}
}

void DebugScene::Draw()
{
	DrawString(0, 0, L"DebugScene", Game::WhiteColor());

	//ハイスコア
	const SaveData& saveData = sceneManager_.GetSaveData();
	DrawFormatString(kMenuX, kSaveInfoY + kSaveInfoInterval, Game::WhiteColor(), L"ハイスコア:%d", saveData.GetHighScore());

	const int itemNum = GetItemNum();
	for (int i = 0; i < itemNum; ++i)
	{
		const int y = kMenuY + kMenuInterval * i;

		//選んでいる項目は色を変えてカーソルを出す
		const bool isSelected = (i == cursor_);
		const unsigned int color = isSelected ? Game::YellowColor() : Game::WhiteColor();
		if (isSelected)
		{
			DrawString(kMenuX - kCursorOffsetX, y, L"→", color);
		}


		DrawString(kMenuX, y, stages_[i].name.c_str(), color);
	}

	fade_.Draw();
}

int DebugScene::GetItemNum() const
{
	return static_cast<int>(stages_.size());
}
