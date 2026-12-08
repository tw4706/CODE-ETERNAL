#include "TutorialCardScene.h"
#include "SceneManager.h"
#include "ButtonIcon.h"
#include "Input.h"
#include "Game.h"
#include "SoundManager.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include <cwchar>

namespace
{
	//フォントの大きさと太さ
	constexpr int kTitleFontSize = 30;
	constexpr int kTextFontSize = 22;
	constexpr int kButtonFontSize = 18;
	constexpr int kSmallFontSize = 16;
	constexpr int kFontThick = 3;

	//カードの大きさ(画面の真ん中に置く)
	constexpr int kCardWidth = 1000;
	constexpr int kCardHeight = 380;
	constexpr int kPadding = 28;

	//動画の枠(16:9)
	constexpr int kMovieWidth = 480;
	constexpr int kMovieHeight = 270;

	//見出しの上の小さな札と、見出しから本文までの距離
	constexpr int kLabelHeight = 26;
	constexpr int kTitleGap = 54;
	constexpr int kLineHeight = 32;

	//ボタンと名前の間
	constexpr int kButtonLabelSpace = 10;

	//左の色の帯の太さ
	constexpr int kAccentWidth = 4;

	//後ろを暗くする濃さとカードの背景の濃さ
	constexpr int kBackDarkAlpha = 150;
	constexpr int kCardAlpha = 230;

	//ページを開いてから送れるようになるまで(読まずに連打で消えないように)
	constexpr int kCloseWaitFrame = 30;

	//出る・消えるのにかけるフレーム
	constexpr int kFadeFrame = 10;

	//動画が無いときの砂嵐の線
	constexpr int kNoiseLineNum = 40;
	constexpr int kNoiseLineAlpha = 40;

	//案内の明滅の速さと、一番薄いときの割合
	constexpr float kBlinkSpeed = 0.1f;
	constexpr float kGuideMinRate = 0.5f;

	const unsigned int kAccentColor = GetColor(200, 60, 50);
	const unsigned int kCardColor = GetColor(14, 14, 16);
	const unsigned int kDimColor = GetColor(150, 150, 140);

	/// <summary>
	/// 改行で行に分ける
	/// </summary>
	std::vector<std::wstring> SplitLines(const std::wstring& text)
	{
		std::vector<std::wstring> lines;
		size_t start = 0;
		while (true)
		{
			const size_t end = text.find(L'\n', start);
			lines.push_back(text.substr(start, end - start));
			if (end == std::wstring::npos) break;
			start = end + 1;
		}
		return lines;
	}

	/// <summary>
	/// 文字の幅
	/// </summary>
	int TextWidth(const wchar_t* text, int font)
	{
		return GetDrawStringWidthToHandle(text, static_cast<int>(wcslen(text)), font);
	}
}

TutorialCardScene::TutorialCardScene(SceneManager& sceneManager, const std::vector<TutorialCardData>& pages) :
	Scene(sceneManager),
	pages_(pages)
{
}

TutorialCardScene::~TutorialCardScene()
{
	ReleaseMovie();
}

void TutorialCardScene::Init()
{
	titleFont_.Create(kTitleFontSize, kFontThick);
	textFont_.Create(kTextFontSize, kFontThick);
	buttonFont_.Create(kButtonFontSize, kFontThick, GameFont::kLatin);
	smallFont_.Create(kSmallFontSize, kFontThick, GameFont::kLatin);

	OpenPage(0);
	SoundManager::GetInstance().PlaySe(SoundManager::SeType::Decide);
}

void TutorialCardScene::Update()
{
	frame_++;
	pageFrame_++;

	//動画が終わったら頭から流し直す
	if (movieHandle_ != -1 && GetMovieStateToGraph(movieHandle_) == 0)
	{
		SeekMovieToGraph(movieHandle_, 0);
		PlayMovieToGraph(movieHandle_);
	}

	//閉じている途中
	if (closeFrame_ >= 0)
	{
		closeFrame_++;
		if (closeFrame_ >= kFadeFrame) sceneManager_.PopScene();
		return;
	}

	if (pageFrame_ < kCloseWaitFrame) return;

	const Input& input = Input::GetInstance();
	const bool isLastPage = page_ >= static_cast<int>(pages_.size()) - 1;

	//Aで次のページへ。最後のページかBなら閉じる
	if (input.IsTriggered("next") && !isLastPage)
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::CursorMove);
		OpenPage(page_ + 1);
		return;
	}
	if (input.IsTriggered("next") || input.IsTriggered("back"))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::Decide);
		closeFrame_ = 0;
	}
}

void TutorialCardScene::Draw()
{
	if (pages_.empty()) return;
	const TutorialCardData& card = pages_[page_];

	//出る・消えるときの濃さ
	float rate = (std::min)(static_cast<float>(frame_) / kFadeFrame, 1.0f);
	if (closeFrame_ >= 0) rate = 1.0f - static_cast<float>(closeFrame_) / kFadeFrame;
	rate = std::clamp(rate, 0.0f, 1.0f);
	const int alpha = static_cast<int>(255 * rate);

	//後ろのゲームを暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kBackDarkAlpha * rate));
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), true);

	//カード
	const int left = (Game::kScreenWidth - kCardWidth) / 2;
	const int top = (Game::kScreenHeight - kCardHeight) / 2;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kCardAlpha * rate));
	DrawBox(left, top, left + kCardWidth, top + kCardHeight, kCardColor, true);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(left, top, left + kAccentWidth, top + kCardHeight, kAccentColor, true);

	//左に動画
	const int movieLeft = left + kPadding;
	const int movieTop = top + (kCardHeight - kMovieHeight) / 2;
	if (movieHandle_ != -1)
	{
		DrawExtendGraph(movieLeft, movieTop, movieLeft + kMovieWidth, movieTop + kMovieHeight, movieHandle_, false);
	}
	else
	{
		DrawNoSignal(movieLeft, movieTop, kMovieWidth, kMovieHeight);
	}
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(movieLeft, movieTop, movieLeft + kMovieWidth, movieTop + kMovieHeight, kDimColor, false);

	//右に札とページ・ボタンと名前・説明
	const int textLeft = movieLeft + kMovieWidth + kPadding;
	const int textRight = left + kCardWidth - kPadding;
	int y = movieTop;
	DrawStringToHandle(textLeft, y, L"TUTORIAL", kAccentColor, smallFont_.Get());
	if (pages_.size() > 1)
	{
		wchar_t pageText[16] = {};
		swprintf_s(pageText, L"%d / %d", page_ + 1, static_cast<int>(pages_.size()));
		DrawStringToHandle(textRight - TextWidth(pageText, smallFont_.Get()), y, pageText, kDimColor, smallFont_.Get());
	}
	y += kLabelHeight;

	const int buttonFont = buttonFont_.Get();
	ButtonIcon::Draw(textLeft, y + kTitleFontSize / 2, card.button, alpha, buttonFont, kButtonFontSize);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	const int titleLeft = textLeft + ButtonIcon::GetWidth(card.button, buttonFont) + kButtonLabelSpace;
	DrawStringToHandle(titleLeft, y, card.action.c_str(), Game::WhiteColor(), titleFont_.Get());
	y += kTitleGap;

	for (const std::wstring& line : SplitLines(card.text))
	{
		DrawStringToHandle(textLeft, y, line.c_str(), Game::WhiteColor(), textFont_.Get());
		y += kLineHeight;
	}

	//送る・閉じる案内(送れるようになってから明滅させる)
	if (pageFrame_ >= kCloseWaitFrame && closeFrame_ < 0)
	{
		const float wave = (std::sin(frame_ * kBlinkSpeed) + 1.0f) * Game::kHalf;
		const int guideAlpha = static_cast<int>(alpha * (kGuideMinRate + (1.0f - kGuideMinRate) * wave));
		const bool isLastPage = page_ >= static_cast<int>(pages_.size()) - 1;
		const wchar_t* const guideText = isLastPage ? L"閉じる" : L"次へ";
		const int guideFont = textFont_.Get();
		const int guideWidth = TextWidth(guideText, guideFont);
		const int guideCenterY = top + kCardHeight - kPadding;
		const int buttonLeft = textRight - guideWidth - kButtonLabelSpace - ButtonIcon::GetWidth(L"A", buttonFont);
		ButtonIcon::Draw(buttonLeft, guideCenterY, L"A", guideAlpha, buttonFont, kButtonFontSize);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, guideAlpha);
		DrawStringToHandle(textRight - guideWidth, guideCenterY - kTextFontSize / 2, guideText, kDimColor, guideFont);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TutorialCardScene::OpenPage(int page)
{
	ReleaseMovie();
	page_ = page;
	pageFrame_ = 0;
	if (page_ >= static_cast<int>(pages_.size())) return;

	//動画は音を消してループさせる
	const std::wstring& path = pages_[page_].moviePath;
	if (path.empty()) return;
	movieHandle_ = LoadGraph(path.c_str());
	if (movieHandle_ == -1) return;
	ChangeMovieVolumeToGraph(0, movieHandle_);
	PlayMovieToGraph(movieHandle_);
}

void TutorialCardScene::ReleaseMovie()
{
	if (movieHandle_ == -1) return;
	PauseMovieToGraph(movieHandle_);
	DeleteGraph(movieHandle_);
	movieHandle_ = -1;
}

void TutorialCardScene::DrawNoSignal(int left, int top, int width, int height) const
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	DrawBox(left, top, left + width, top + height, Game::BlackColor(), true);

	//横線をばらばらに流して砂嵐にする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kNoiseLineAlpha);
	for (int i = 0; i < kNoiseLineNum; ++i)
	{
		const int y = top + GetRand(height - 1);
		DrawLine(left, y, left + width, y, Game::WhiteColor());
	}

	const wchar_t* const text = L"NO SIGNAL";
	const int font = smallFont_.Get();
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	DrawStringToHandle(left + (width - TextWidth(text, font)) / 2, top + (height - kSmallFontSize) / 2, text, kDimColor, font);
}
