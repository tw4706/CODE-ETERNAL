#include "PauseScene.h"
#include "MenuCursor.h"
#include "SceneManager.h"
#include "Game/GameScene.h"
#include "DebugScene.h"
#include "StageSelectScene.h"
#include "Game.h"
#include "Input.h"
#include "SaveData.h"
#include "SoundManager.h"
#include "ButtonIcon.h"
#include <DxLib.h>
#include <algorithm>
#include <iterator>
#include <memory>

namespace
{
	//ポーズ画面の項目
	enum class Menu
	{
		Setting,		//設定
		Retry,			//リトライ
		StageSelect,	//ステージ選択
	};

	//ポーズ画面の項目の名前(Menuの順)
	const wchar_t* const kMenuNames[] = { L"設定", L"リトライ", L"ステージ選択" };
	constexpr int kMenuNum = static_cast<int>(std::size(kMenuNames));

	//設定画面の項目
	enum class SettingMenu
	{
		SensitivityX,	//カメラ感度(水平)
		SensitivityY,	//カメラ感度(上下)
		AimAssist,		//エイムアシスト
		Back,			//戻る
	};

	//設定画面の項目の名前(SettingMenuの順)
	const wchar_t* const kSettingMenuNames[] = { L"カメラ感度(水平)", L"カメラ感度(上下)", L"エイムアシスト", L"戻る" };
	constexpr int kSettingMenuNum = static_cast<int>(std::size(kSettingMenuNames));

	//スライダーで変える項目の数(SettingMenuの先頭から)
	constexpr int kSliderNum = static_cast<int>(SettingMenu::Back);

	//スライダーの位置と大きさ
	constexpr int kSliderX = 680;
	constexpr int kSliderWidth = 240;
	constexpr int kSliderCenterOffsetY = 16;
	constexpr int kSliderBarHalfHeight = 3;
	constexpr int kSliderKnobRadius = 12;

	//スライダーの空いている部分の色
	constexpr int kSliderEmptyGray = 100;

	//スライダーと数字の間隔
	constexpr int kSliderValueOffsetX = 32;

	//フォントの大きさと太さ
	constexpr int kTitleFontSize = 72;
	constexpr int kTextFontSize = 32;
	constexpr int kFontThick = 3;

	//背景の暗さ
	constexpr int kBackAlpha = 150;

	//見出しと項目の位置
	constexpr int kTitleY = 200;
	constexpr int kMenuX = 560;
	constexpr int kSettingMenuX = 360;
	constexpr int kMenuY = 400;
	constexpr int kMenuInterval = 50;

	//選んでいない項目の色
	const unsigned int kUnselectedColor = GetColor(130, 130, 130);

	//戻るの案内の文字と、画面の右下からの余白
	const std::vector<ButtonIcon::GuideItem> kBackGuide = { { L"B", L"戻る" } };
	constexpr int kBackGuideMarginX = 40;
	constexpr int kBackGuideMarginY = 40;
}

PauseScene::PauseScene(SceneManager& sceneManager, const StageInfo& stage, int carryAmmo) :
	Scene(sceneManager),
	stage_(stage),
	carryAmmo_(carryAmmo)
{
}

PauseScene::~PauseScene()
{
}

void PauseScene::Init()
{
	page_ = Page::Main;
	cursor_ = 0;
	nextScene_ = nullptr;
	isSettingChanged_ = false;

	titleFontHandle_.Create(kTitleFontSize, kFontThick);
	textFontHandle_.Create(kTextFontSize, kFontThick);
	cursorBar_.Init();
}

void PauseScene::Update()
{
	fade_.Update();
	UpdateCursor();

	//真っ暗になったら下のゲームシーンごと入れ替える
	if (fade_.IsFadeOutEnd())
	{
		sceneManager_.ResetScene(nextScene_);
		return;
	}

	//フェード中は操作できない
	if (fade_.IsFading()) return;

	switch (page_)
	{
	case Page::Main:
		UpdateMain();
		break;

	case Page::Setting:
		UpdateSetting();
		break;
	}
}

void PauseScene::Draw()
{
	//後ろのゲーム画面を暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kBackAlpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//見出し
	const wchar_t* title = (page_ == Page::Main) ? L"PAUSE" : L"設定";
	const int titleWidth = GetDrawStringWidthToHandle(title, static_cast<int>(wcslen(title)), titleFontHandle_.Get());
	DrawStringToHandle((Game::kScreenWidth - titleWidth) / 2, kTitleY, title, Game::WhiteColor(), titleFontHandle_.Get());

	switch (page_)
	{
	case Page::Main:
		DrawMenu(kMenuNames, kMenuNum, kMenuX);
		break;

	case Page::Setting:
		DrawMenu(kSettingMenuNames, kSettingMenuNum, kSettingMenuX);
		DrawSetting();
		break;
	}

	//右下に戻るの案内
	const int font = textFontHandle_.Get();
	const int guideWidth = ButtonIcon::GetGuideWidth(kBackGuide, font, font, ButtonIcon::kDefaultHeight);
	ButtonIcon::DrawGuide(Game::kScreenWidth - guideWidth - kBackGuideMarginX, Game::kScreenHeight - kTextFontSize / 2 - kBackGuideMarginY,
		kBackGuide, 255, font, kTextFontSize, font, Game::WhiteColor(), ButtonIcon::kDefaultHeight);

	fade_.Draw();
}

void PauseScene::UpdateMain()
{
	const Input& input = Input::GetInstance();

	//戻るボタンで再開する
	if (input.IsTriggered("back"))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::Cancel);
		sceneManager_.PopScene();
		return;
	}

	cursor_ = MoveMenuCursor(cursor_, kMenuNum);

	if (!input.IsTriggered("next")) return;
	SoundManager::GetInstance().PlaySe(SoundManager::SeType::Decide);

	switch (static_cast<Menu>(cursor_))
	{
	case Menu::Setting:
		page_ = Page::Setting;
		cursor_ = 0;
		cursorBar_.Reset();
		return;

	case Menu::Retry:
		nextScene_ = std::make_shared<GameScene>(sceneManager_, stage_, true, carryAmmo_);
		break;

	case Menu::StageSelect:
		nextScene_ = std::make_shared<StageSelectScene>(sceneManager_);
		break;
	}
	fade_.StartFadeOut();
}

void PauseScene::UpdateSetting()
{
	const Input& input = Input::GetInstance();

	//戻るボタンでメインに戻る
	if (input.IsTriggered("back"))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::Cancel);
		BackToMain();
		return;
	}

	cursor_ = MoveMenuCursor(cursor_, kSettingMenuNum);

	//左右で設定の値を変える
	if (input.IsTriggered("left"))
	{
		ChangeSetting(-1);
	}
	if (input.IsTriggered("right"))
	{
		ChangeSetting(1);
	}

	if (!input.IsTriggered("next")) return;

	if (static_cast<SettingMenu>(cursor_) == SettingMenu::Back)
	{
		BackToMain();
	}
}

void PauseScene::BackToMain()
{
	SaveIfChanged();

	//カーソルは設定の項目に戻す
	page_ = Page::Main;
	cursor_ = static_cast<int>(Menu::Setting);
	cursorBar_.Reset();
}

void PauseScene::UpdateCursor()
{
	const bool isMain = (page_ == Page::Main);
	const wchar_t* const* names = isMain ? kMenuNames : kSettingMenuNames;
	const int menuNum = isMain ? kMenuNum : kSettingMenuNum;
	const int x = isMain ? kMenuX : kSettingMenuX;

	//いちばん長い項目の中央に合わせる
	int maxWidth = 0;
	for (int i = 0; i < menuNum; ++i)
	{
		maxWidth = (std::max)(maxWidth, GetDrawStringWidthToHandle(names[i], static_cast<int>(wcslen(names[i])), textFontHandle_.Get()));
	}

	const float centerX = x + maxWidth * 0.5f;
	const float centerY = static_cast<float>(kMenuY + kMenuInterval * cursor_ + kTextFontSize / 2);
	cursorBar_.SetTarget(centerX, centerY);
	cursorBar_.Update();
}

void PauseScene::DrawMenu(const wchar_t* const names[], int menuNum, int x) const
{
	cursorBar_.Draw();

	for (int i = 0; i < menuNum; ++i)
	{
		const int y = kMenuY + kMenuInterval * i;
		const unsigned int color = (i == cursor_) ? Game::WhiteColor() : kUnselectedColor;
		DrawStringToHandle(x, y, names[i], color, textFontHandle_.Get());
	}
}

void PauseScene::DrawSetting() const
{
	const SaveData& saveData = sceneManager_.GetSaveData();

	//スライダーの値と範囲
	const int values[kSliderNum] = { saveData.GetCameraSensitivityX(), saveData.GetCameraSensitivityY(), saveData.GetAimAssistLevel() };
	const int minValues[kSliderNum] = { SaveData::kMinCameraSensitivity, SaveData::kMinCameraSensitivity, 0 };
	const int maxValues[kSliderNum] = { SaveData::kMaxCameraSensitivity, SaveData::kMaxCameraSensitivity, SaveData::kMaxAimAssistLevel };

	//項目の横に今の段階をスライダーで出す
	for (int i = 0; i < kSliderNum; ++i)
	{
		const int y = kMenuY + kMenuInterval * i;
		const unsigned int color = (i == cursor_) ? Game::WhiteColor() : kUnselectedColor;
		DrawSlider(y, values[i], minValues[i], maxValues[i], color);
	}
}

void PauseScene::ChangeSetting(int add)
{
	SaveData& saveData = sceneManager_.GetSaveData();

	switch (static_cast<SettingMenu>(cursor_))
	{
	case SettingMenu::SensitivityX:
		saveData.SetCameraSensitivityX(std::clamp(saveData.GetCameraSensitivityX() + add, SaveData::kMinCameraSensitivity, SaveData::kMaxCameraSensitivity));
		break;

	case SettingMenu::SensitivityY:
		saveData.SetCameraSensitivityY(std::clamp(saveData.GetCameraSensitivityY() + add, SaveData::kMinCameraSensitivity, SaveData::kMaxCameraSensitivity));
		break;

	case SettingMenu::AimAssist:
		saveData.SetAimAssistLevel(std::clamp(saveData.GetAimAssistLevel() + add, 0, SaveData::kMaxAimAssistLevel));
		break;

	default:
		//スライダーの項目以外では何もしない
		return;
	}
	isSettingChanged_ = true;
}

void PauseScene::DrawSlider(int y, int value, int minValue, int maxValue, unsigned int color) const
{
	const int centerY = y + kSliderCenterOffsetY;
	const int right = kSliderX + kSliderWidth;

	//段階からつまみの位置を求める
	const float rate = static_cast<float>(value - minValue) / (maxValue - minValue);
	const int knobX = kSliderX + static_cast<int>(kSliderWidth * rate);

	//バー全体を灰色で描き、つまみまでを色で塗る
	const unsigned int emptyColor = GetColor(kSliderEmptyGray, kSliderEmptyGray, kSliderEmptyGray);
	DrawBox(kSliderX, centerY - kSliderBarHalfHeight, right, centerY + kSliderBarHalfHeight, emptyColor, TRUE);
	DrawBox(kSliderX, centerY - kSliderBarHalfHeight, knobX, centerY + kSliderBarHalfHeight, color, TRUE);

	//つまみ
	DrawCircle(knobX, centerY, kSliderKnobRadius, color, TRUE);

	//スライダーの右に数字を出す
	if (value == 0)
	{
		DrawStringToHandle(right + kSliderValueOffsetX, y, L"OFF", color, textFontHandle_.Get());
	}
	else
	{
		DrawFormatStringToHandle(right + kSliderValueOffsetX, y, color, textFontHandle_.Get(), L"%d", value);
	}
}

void PauseScene::SaveIfChanged()
{
	if (!isSettingChanged_) return;

	sceneManager_.GetSaveData().Save();
	isSettingChanged_ = false;
}
