#include "StageSelectScene.h"
#include "TitleScene.h"
#include "Game/GameScene.h"
#include "SceneManager.h"
#include "MenuCursor.h"
#include "SaveData.h"
#include "Game.h"
#include "Input.h"
#include "TextUtil.h"
#include "CSV.h"
#include "HorrorUi.h"
#include "SoundManager.h"
#include "ButtonIcon.h"
#include <DxLib.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cwchar>
#include <iterator>

namespace
{
	//ステージ一覧のCSVのパス
	const wchar_t* const kStageListPath = L"data/CSV/StageList.csv";

	//文字
	const wchar_t* const kNoSignalText = L"NO SIGNAL";
	const std::vector<ButtonIcon::GuideItem> kGuideItems = { { L"UD", L"切り替え" }, { L"A", L"接続開始" }, { L"B", L"戻る" } };
	const wchar_t* const kConnectText = L"CONNECTING";
	const wchar_t* const kLoadingText = L"LOADING";
	const wchar_t* const kStartText = L"作戦開始";
	const wchar_t* const kHintText = L"OPERATOR MEMO";
	const std::vector<ButtonIcon::GuideItem> kBriefingGuideItems = { { L"LR", L"ヒント切り替え" } };

	//ヒントのCSVのパス
	const wchar_t* const kTipsPath = L"data/CSV/Tips.csv";

	//フォント
	constexpr int kHeadFontSize = 30;
	constexpr int kNameFontSize = 40;
	constexpr int kTextFontSize = 24;
	constexpr int kSmallFontSize = 18;
	constexpr int kFontThick = 3;

	//HUDの文字の大きさと、右下の操作説明の位置(画面の端からの距離)
	constexpr int kHudFontSize = 20;
	constexpr int kHudMargin = 40;
	constexpr int kHudTextOffset = 24;

	//映像(白黒の色味・暗さ・拡大率・横の揺れ)
	constexpr int kMonoCb = -15;
	constexpr int kMonoCr = -25;
	constexpr int kViewDarkAlpha = 110;
	constexpr float kViewScale = 1.08f;
	constexpr float kViewDriftWidth = 24.0f;
	constexpr float kViewDriftSpeed = 0.004f;

	//切り替えの砂嵐
	constexpr int kCutFrame = 12;
	constexpr int kCutLineNum = 60;
	constexpr int kCutLineMaxHeight = 6;
	constexpr int kCutAlpha = 200;

	//映像のないステージの砂嵐
	constexpr int kNoSignalLineNum = 120;
	constexpr int kNoSignalMaxGray = 90;

	//カメラの首振り(フレーム数・途中で暗くする濃さ)
	constexpr int kPanFrame = 20;
	constexpr int kPanDarkAlpha = 90;

	//小さい英字の大きさ
	constexpr int kLabelFontSize = 14;

	//チャンネルの一覧(右上)
	constexpr int kChannelRight = 1200;
	constexpr int kChannelTop = 130;
	constexpr int kChannelWidth = 470;
	constexpr int kChannelRowHeight = 40;
	constexpr int kChannelPadding = 16;
	constexpr int kChannelNumberX = 34;
	constexpr int kChannelNameX = 130;
	constexpr int kChannelNameWidth = 170;
	constexpr int kChannelBackAlpha = 150;
	constexpr int kChannelMarkSize = 10;

	//ステージの名前と説明(左下)
	constexpr int kInfoX = 88;
	constexpr int kInfoTop = 410;
	constexpr int kInfoBandTop = 390;
	constexpr int kInfoBandBottom = 640;
	constexpr int kInfoBandWidth = 820;
	constexpr int kInfoBandAlpha = 170;
	constexpr int kInfoGap = 10;
	constexpr int kDescWidth = 640;

	//決定してから暗転を始めるまで(カメラが寄っていく)
	constexpr int kConnectFrame = 30;
	constexpr float kConnectScale = 2.2f;
	constexpr int kLockMaxHalfWidth = 360;
	constexpr int kLockMinHalfWidth = 110;
	constexpr float kLockAspect = 0.6f;
	constexpr int kLockCornerLength = 30;
	constexpr int kLockCrossSize = 12;
	constexpr int kConnectTextGap = 24;

	//読み込み画面の操作説明の位置
	constexpr int kGuideY = 686;

	//文字送りの間隔
	constexpr int kTypeInterval = 2;
	constexpr int kTypeMax = 1000;

	//文字送りの音を鳴らす文字数の間隔
	constexpr int kTypeSeInterval = 3;

	//文字送りの音を鳴らさない文字か
	bool IsSilentChar(wchar_t ch)
	{
		return ch == L'\n' || ch == L' ' || ch == L'　' || ch == L'。' || ch == L'、' || ch == L'・';
	}

	//暗転中の作戦名
	constexpr int kBriefingFadeFrame = 40;
	constexpr int kBriefingNumberY = 110;
	constexpr int kBriefingGap = 10;
	constexpr int kBriefingLineHalfWidth = 200;
	constexpr int kBriefingNameMaxWidth = 1120;

	//始めるボタンを押してから消えるまでのフレーム
	constexpr int kLeaveFrame = 30;

	//右下のロードゲージ(右端・幅・各段の上端)
	constexpr int kGaugeRight = 1220;
	constexpr int kGaugeWidth = 340;
	constexpr int kGaugeY = 632;
	constexpr int kGaugeHeight = 3;
	constexpr int kGaugeLabelY = 642;

	//読み込みの進み具合(モデルの読み込みまでの割合・組み立て中)
	constexpr float kLoadShare = 0.9f;
	constexpr float kPrepareRate = 0.95f;

	//ゲージの下に出す今の段階
	const wchar_t* const kLoadSteps[] = { L"潜入準備", L"区画の地形", L"巡回データ", L"敵の配置", L"最終確認" };
	constexpr int kLoadStepNum = static_cast<int>(std::size(kLoadSteps));

	//準備ができたらゲージを消し、少し遅れてボタンを出す
	constexpr int kGaugeFadeFrame = 20;
	constexpr int kButtonDelayFrame = 12;
	constexpr int kButtonInFrame = 18;
	constexpr float kButtonSlide = 24.0f;
	constexpr int kButtonCenterY = 600;
	constexpr int kButtonFontSize = 18;
	constexpr int kButtonLabelSpace = 12;

	//ボタンの明滅(速さ・いちばん薄いときの濃さ)
	constexpr float kButtonBlinkSpeed = 0.06f;
	constexpr float kButtonMinRate = 0.55f;

	//背景の写真の暗さと、下を文字が読めるように暗くする帯
	constexpr int kBackDarkAlpha = 140;
	constexpr int kBottomShadeTop = 400;
	constexpr int kBottomShadeSteps = 16;
	constexpr int kBottomShadeMaxAlpha = 160;

	//ヒント(左下。見出しの高さ・上下の線・中の余白)
	constexpr int kTipLeft = 60;
	constexpr int kTipWidth = 600;
	constexpr int kTipLabelY = 520;
	constexpr int kTipTop = 548;
	constexpr int kTipBottom = 676;
	constexpr int kTipPadding = 14;
	constexpr int kTipGap = 6;
	constexpr int kTipBackAlpha = 90;
	constexpr int kTipTextWidth = kTipWidth - kTipPadding * 2;
	constexpr int kTipButtonSpace = 10;

	//色
	const unsigned int kBackColor = GetColor(8, 6, 6);
	const unsigned int kAccentColor = GetColor(150, 10, 10);
	const unsigned int kTextColor = GetColor(215, 210, 200);
	const unsigned int kDimColor = GetColor(215, 210, 200);
	const unsigned int kFrameColor = GetColor(70, 64, 56);
	const unsigned int kSelectColor = GetColor(40, 34, 30);
	const unsigned int kPhotoBackColor = GetColor(15, 14, 13);

	//監視カメラの表示の色(タイトルと同じ)
	const unsigned int kHudColor = GetColor(190, 200, 185);
	const unsigned int kRecColor = GetColor(220, 20, 20);

	/// <summary>
	/// 0から1を、終わりに向かってゆっくりにする
	/// </summary>
	float EaseOut(float rate)
	{
		const float inv = 1.0f - rate;
		return 1.0f - inv * inv * inv;
	}

	/// <summary>
	/// 0から1を、始めと終わりをゆっくりにする
	/// </summary>
	float EaseInOut(float rate)
	{
		return rate < Game::kHalf ? 4.0f * rate * rate * rate : 1.0f - std::pow(-2.0f * rate + 2.0f, 3.0f) * Game::kHalf;
	}

	/// <summary>
	/// 四隅のL字の枠
	/// </summary>
	void DrawCorners(int left, int top, int right, int bottom, int length, unsigned int color)
	{
		DrawLine(left, top, left + length, top, color, 2);
		DrawLine(left, top, left, top + length, color, 2);
		DrawLine(right, top, right - length, top, color, 2);
		DrawLine(right, top, right, top + length, color, 2);
		DrawLine(left, bottom, left + length, bottom, color, 2);
		DrawLine(left, bottom, left, bottom - length, color, 2);
		DrawLine(right, bottom, right - length, bottom, color, 2);
		DrawLine(right, bottom, right, bottom - length, color, 2);
	}


	/// <summary>
	/// 中央寄せの左端
	/// </summary>
	int CenterX(const wchar_t* text, int font, int left, int right)
	{
		const int width = GetDrawStringWidthToHandle(text, static_cast<int>(wcslen(text)), font);
		return left + (right - left - width) / 2;
	}

	/// <summary>
	/// CSVの「\n」を改行にする
	/// </summary>
	std::wstring ToMultiLine(const std::wstring& text)
	{
		std::wstring result;
		for (size_t i = 0; i < text.size(); ++i)
		{
			if (text[i] == L'\\' && i + 1 < text.size() && text[i + 1] == L'n')
			{
				result += L'\n';
				++i;
				continue;
			}
			result += text[i];
		}
		return result;
	}
}

StageSelectScene::StageSelectScene(SceneManager& sceneManager) :
	Scene(sceneManager)
{
}

StageSelectScene::~StageSelectScene()
{
	for (int handle : thumbHandles_)
	{
		if (handle != -1) DeleteGraph(handle);
	}
	if (briefingBackHandle_ != -1) DeleteGraph(briefingBackHandle_);
}

void StageSelectScene::Init()
{
	step_ = Step::Select;
	isBack_ = false;

	//ステージの一覧を読み込む
	auto stages = LoadStageList(kStageListPath);

	//ステージセレクトに出すものだけを選択
	std::vector<StageInfo> selectStages;
	for (const StageInfo& stage : stages)
	{
		if (stage.isSelectable) selectStages.push_back(stage);
	}
	stages_ = std::move(selectStages);

	//見た目の準備
	CreateFonts();
	BuildStageViews();

	//前回遊んだステージのカメラから始める
	int startCursor = 0;
	const std::string& lastId = sceneManager_.GetSaveData().GetLastStageId();
	for (int i = 0; i < static_cast<int>(stages_.size()); ++i)
	{
		if (stages_[i].id == lastId) startCursor = i;
	}
	SetCursor(startCursor);
	connectFrame_ = -1;

	SoundManager::GetInstance().PlayBgm(SoundManager::BgmType::StageSelect);

	fade_.StartFadeIn();
}

void StageSelectScene::Update()
{
	fade_.Update();
	noise_.Update();
	frame_++;
	viewFrame_++;
	if (cutFrame_ > 0) cutFrame_--;
	if (panFrame_ > 0) panFrame_--;

	if (step_ == Step::Briefing)
	{
		UpdateBriefing();
		return;
	}

	if (fade_.IsFadeOutEnd())
	{
		if (isBack_)
		{
			sceneManager_.ChangeScene(std::make_shared<TitleScene>(sceneManager_));
			return;
		}
		StartBriefing();
		return;
	}

	//文字送りはフェード中も進める
	if (frame_ % kTypeInterval == 0)
	{
		typedNum_ = (std::min)(typedNum_ + 1, kTypeMax);

		//数文字おきに文字送りの音
		if (connectFrame_ < 0 && !isBack_ && !descriptions_.empty() && typedNum_ % kTypeSeInterval == 0)
		{
			const std::wstring& desc = descriptions_[cursor_];
			if (typedNum_ <= static_cast<int>(desc.size()) && !IsSilentChar(desc[typedNum_ - 1]))
			{
				SoundManager::GetInstance().PlaySe(SoundManager::SeType::TextType);
			}
		}

		//文字が出終わったら止める
		if (!descriptions_.empty() && typedNum_ == static_cast<int>(descriptions_[cursor_].size()))
		{
			SoundManager::GetInstance().StopSe(SoundManager::SeType::TextType);
		}
	}

	//決定後はカメラが寄り切るか、もう一度押したら暗転する
	if (connectFrame_ >= 0)
	{
		connectFrame_++;
		if (!fade_.IsFading() && (connectFrame_ >= kConnectFrame || Input::GetInstance().IsTriggered("next")))
		{
			fade_.StartFadeOut();
		}
		return;
	}

	if (fade_.IsFading()) return;

	UpdateSelect();
}

void StageSelectScene::UpdateSelect()
{
	//ステージがからの場合は何もしない
	if (stages_.empty())return;

	//入力
	const Input& input = Input::GetInstance();

	if (input.IsTriggered("back"))
	{
		isBack_ = true;
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::Cancel);

		fade_.StartFadeOut();
		return;
	}

	//カーソル移動
	if (input.IsTriggered("up") || input.IsTriggered("down"))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::CursorMove);
	}
	//上
	if (input.IsTriggered("up"))
	{
		if (cursor_ == 0)
		{
			//カーソルが0いかになったら最後に戻す
			ChangeChannel(static_cast<int>(stages_.size()) - 1, -1);
		}
		else
		{
			ChangeChannel(cursor_ - 1, -1);
		}
	}
	//↓
	if (input.IsTriggered("down"))
	{
		if (cursor_ == static_cast<int>(stages_.size()) - 1)
		{
			//カーソルが範囲外になったら最初に戻す
			ChangeChannel(0, 1);
		}
		else
		{
			ChangeChannel(cursor_ + 1, 1);
		}
	}

	//決定
	if (input.IsTriggered("next"))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::Decide);
		connectFrame_ = 0;
		return;
	}
}

void StageSelectScene::StartBriefing()
{
	step_ = Step::Briefing;
	frame_ = 0;
	connectFrame_ = -1;
	leaveFrame_ = -1;
	readyFrame_ = -1;
	isPreparing_ = false;

	//裏でGameSceneを作成し、読み込みを始める
	pGameScene_ = std::make_shared<GameScene>(sceneManager_, stages_[cursor_]);
	pGameScene_->StartLoad();

	//ヒントを読み込む
	LoadTips();

	//選んだステージの写真を読み直して白黒にする
	if (briefingBackHandle_ != -1) DeleteGraph(briefingBackHandle_);
	const std::wstring& thumbPath = stages_[cursor_].thumbPath;
	briefingBackHandle_ = thumbPath.empty() ? -1 : LoadGraph(thumbPath.c_str());

	if (briefingBackHandle_ != -1)
	{
		GraphFilter(briefingBackHandle_, DX_GRAPH_FILTER_MONO, 0, 0);
	}
}

void StageSelectScene::UpdateBriefing()
{
	//ヒントは読み込み中も切り替え可能
	UpdateTipPage();

	if (leaveFrame_ >= 0)
	{
		leaveFrame_++;

		//フレームがkLeaveFrame以上になったら、GameSceneに切り替える
		if (leaveFrame_ >= kLeaveFrame)
		{
			SoundManager::GetInstance().StopSe(SoundManager::SeType::TextType);
			sceneManager_.ChangeScene(pGameScene_);
		}
	}

	//読み込みが終了している場合は準備を始める
	if (pGameScene_->IsPrepared())
	{
		if (readyFrame_ < 0) readyFrame_ = frame_;

		const Input& input = Input::GetInstance();

		//決定ボタンで始める
		if (input.IsTriggered("next") && leaveFrame_ == -1)
		{
			leaveFrame_ = 0;
			SoundManager::GetInstance().PlaySe(SoundManager::SeType::StageStart);
		}
	}
	else
	{
		//まだ準備が終わっていない場合は読み込みを始める
		if (pGameScene_->IsLoadFinished())
		{
			pGameScene_->Prepare();
			isPreparing_ = true;
		}
	}
}

void StageSelectScene::CreateFonts()
{
	//見出しは英字だけなのでCinzel、ほかは日本語が入るので標準
	headFont_.Create(kHeadFontSize, kFontThick, GameFont::kLatin);
	nameFont_.Create(kNameFontSize, kFontThick);
	textFont_.Create(kTextFontSize, kFontThick);
	smallFont_.Create(kSmallFontSize, kFontThick);
	hudFont_.Create(kHudFontSize, kFontThick, GameFont::kLatin);
	labelFont_.Create(kLabelFontSize, kFontThick, GameFont::kLatin);
	buttonFont_.Create(kButtonFontSize, kFontThick, GameFont::kLatin);
}

void StageSelectScene::BuildStageViews()
{
	//写真はタイトルの監視映像と同じ色味の白黒にし、説明は左下の幅で折り返しておく
	for (const StageInfo& stage : stages_)
	{
		const int handle = stage.thumbPath.empty() ? -1 : LoadGraph(stage.thumbPath.c_str());
		if (handle != -1)
		{
			GraphFilter(handle, DX_GRAPH_FILTER_MONO, kMonoCb, kMonoCr);
		}
		thumbHandles_.push_back(handle);
		descriptions_.push_back(TextUtil::Wrap(ToMultiLine(stage.description), textFont_.Get(), kDescWidth));
	}
}

void StageSelectScene::UpdateTipPage()
{
	const Input& input = Input::GetInstance();
	const int tipNum = static_cast<int>(tips_.size());
	if (tipNum <= 0) return;

	//端まで行ったら反対の端に回る
	const int prevIndex = tipIndex_;
	if (input.IsTriggered("left")) tipIndex_ = (tipIndex_ + tipNum - 1) % tipNum;
	if (input.IsTriggered("right")) tipIndex_ = (tipIndex_ + 1) % tipNum;

	//めくったら本文の文字送りをやり直す
	if (tipIndex_ != prevIndex)
	{
		tipTypedNum_ = 0;
		SoundManager::GetInstance().StopSe(SoundManager::SeType::TextType);
	}

	//本文を文字送りで出す
	const std::wstring& text = tips_[tipIndex_].text;
	if (frame_ % kTypeInterval != 0 || tipTypedNum_ >= static_cast<int>(text.size())) return;
	tipTypedNum_++;

	//数文字おきに文字送りの音、出し終わったら止める
	if (tipTypedNum_ % kTypeSeInterval == 0 && !IsSilentChar(text[tipTypedNum_ - 1]))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::TextType);
	}
	if (tipTypedNum_ == static_cast<int>(text.size()))
	{
		SoundManager::GetInstance().StopSe(SoundManager::SeType::TextType);
	}
}

void StageSelectScene::LoadTips()
{
	tips_.clear();
	tipIndex_ = 0;
	tipTypedNum_ = 0;

	const CSV::Table csv = CSV::Read(kTipsPath);
	if (csv.empty()) return;

	const int stageCol = CSV::FindColumn(csv, "Stage");
	const int titleCol = CSV::FindColumn(csv, "Title");
	const int textCol = CSV::FindColumn(csv, "Text");
	assert(stageCol != -1 && titleCol != -1 && textCol != -1 && "ヒントのCSVに列がありません");

	//ボタンの列は任意
	const int buttonCol = CSV::FindColumn(csv, "Button");

	const std::string& stageId = stages_[cursor_].id;
	std::vector<Tip> commonTips;
	for (size_t i = 1; i < csv.size(); ++i)
	{
		const CSV::Row& row = csv[i];
		const std::string& stage = CSV::GetCell(row, stageCol);
		if (!stage.empty() && stage != stageId) continue;

		Tip tip;
		tip.title = CSV::ToWString(CSV::GetCell(row, titleCol));
		tip.text = TextUtil::Wrap(ToMultiLine(CSV::ToWString(CSV::GetCell(row, textCol))), textFont_.Get(), kTipTextWidth);
		tip.button = CSV::ToWString(CSV::GetCell(row, buttonCol));

		//空はどのステージでも出す
		if (stage.empty())
		{
			commonTips.push_back(tip);
		}
		else
		{
			tips_.push_back(tip);
		}
	}
	tips_.insert(tips_.end(), commonTips.begin(), commonTips.end());
}

void StageSelectScene::SetCursor(int cursor)
{
	if (cursor < 0 || cursor >= static_cast<int>(stages_.size())) return;
	cursor_ = cursor;
	typedNum_ = 0;
	frame_ = 0;

	//カメラを切り替えた瞬間の砂嵐
	cutFrame_ = kCutFrame;
}

void StageSelectScene::ChangeChannel(int cursor, int dir)
{
	if (cursor == cursor_) return;

	prevCursor_ = cursor_;
	SetCursor(cursor);

	//首振りでつなぐので砂嵐は出さない
	cutFrame_ = 0;
	panFrame_ = kPanFrame;
	panDir_ = dir;
}

std::wstring StageSelectScene::GetFileNumber(int index) const
{
	wchar_t text[16] = {};
	swprintf_s(text, L"FILE %02d", index + 1);
	return text;
}

void StageSelectScene::Draw()
{
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, kBackColor, true);

	if (step_ == Step::Select)
	{
		DrawFeed();
		DrawCut();
		DrawSelectGuide();

		//決定後は一覧と説明を消して狙いの枠を出す
		if (connectFrame_ < 0)
		{
			DrawChannelList();
			DrawInfo();
		}
		else
		{
			DrawConnect();
		}

		noise_.Draw();
	}

	fade_.Draw();

	if (step_ == Step::Briefing)
	{
		DrawBriefing();
		noise_.Draw();
	}
}

void StageSelectScene::DrawLoadStatus(int alpha) const
{
	//読み込みの進み具合
	const bool isReady = pGameScene_ && pGameScene_->IsPrepared();
	float rate = 1.0f;
	if (!isReady)
	{
		rate = isPreparing_ ? kPrepareRate : (pGameScene_ ? pGameScene_->GetLoadRate() : 0.0f) * kLoadShare;
	}

	//準備ができたらゲージを消していく
	float gaugeRate = 1.0f;
	if (readyFrame_ >= 0)
	{
		gaugeRate = 1.0f - std::clamp(static_cast<float>(frame_ - readyFrame_) / kGaugeFadeFrame, 0.0f, 1.0f);
	}
	const int gaugeAlpha = static_cast<int>(alpha * gaugeRate);

	if (gaugeAlpha > 0)
	{
		const int left = kGaugeRight - kGaugeWidth;

		//細いロードゲージ
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, gaugeAlpha);
		DrawBox(left, kGaugeY, kGaugeRight, kGaugeY + kGaugeHeight, kFrameColor, true);
		DrawBox(left, kGaugeY, left + static_cast<int>(kGaugeWidth * rate), kGaugeY + kGaugeHeight, kHudColor, true);

		//その下にLOADINGと今の段階
		DrawStringToHandle(left, kGaugeLabelY, kLoadingText, kDimColor, labelFont_.Get());
		const int step = (std::min)(kLoadStepNum - 1, static_cast<int>(rate * kLoadStepNum));
		const wchar_t* stepText = kLoadSteps[step];
		DrawStringToHandle(kGaugeRight - TextUtil::GetWidth(stepText, smallFont_.Get()), kGaugeLabelY, stepText, kDimColor, smallFont_.Get());

		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	DrawStartButton(alpha);
}

void StageSelectScene::DrawStartButton(int alpha) const
{
	if (readyFrame_ < 0) return;

	//ゲージが消えてから右から入ってくる
	const float inRate = std::clamp(static_cast<float>(frame_ - readyFrame_ - kButtonDelayFrame) / kButtonInFrame, 0.0f, 1.0f);
	if (inRate <= 0.0f) return;
	const float slide = (1.0f - EaseOut(inRate)) * kButtonSlide;

	//ゆっくり明滅させる
	const float wave = (std::sin(frame_ * kButtonBlinkSpeed) + 1.0f) * Game::kHalf;
	const float blink = kButtonMinRate + (1.0f - kButtonMinRate) * wave;
	const int buttonAlpha = static_cast<int>(alpha * inRate * blink);

	//右端にそろえて「A 作戦開始」
	const int buttonFont = buttonFont_.Get();
	const int labelFont = textFont_.Get();
	const int buttonWidth = ButtonIcon::GetWidth(L"A", buttonFont);
	const int labelWidth = TextUtil::GetWidth(kStartText, labelFont);
	const int left = static_cast<int>(kGaugeRight - buttonWidth - kButtonLabelSpace - labelWidth + slide);

	ButtonIcon::Draw(left, kButtonCenterY, L"A", buttonAlpha, buttonFont, kButtonFontSize, ButtonIcon::Style::Solid);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, buttonAlpha);
	DrawStringToHandle(left + buttonWidth + kButtonLabelSpace, kButtonCenterY - kTextFontSize / 2, kStartText, kTextColor, labelFont);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void StageSelectScene::DrawTips(int alpha) const
{
	if (tips_.empty()) return;

	const int right = kTipLeft + kTipWidth;

	//見出しと何枚目か
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawStringToHandle(kTipLeft, kTipLabelY, kHintText, kHudColor, hudFont_.Get());
	wchar_t page[32] = {};
	swprintf_s(page, L"%02d / %02d", tipIndex_ + 1, static_cast<int>(tips_.size()));
	const int pageWidth = TextUtil::GetWidth(page, labelFont_.Get());
	DrawStringToHandle(right - pageWidth, kTipLabelY + kHudFontSize - kLabelFontSize, page, kDimColor, labelFont_.Get());

	//下地は薄くして、上下に細い線だけ引く
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha * kTipBackAlpha / 255);
	DrawBox(kTipLeft, kTipTop, right, kTipBottom, Game::BlackColor(), true);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawLine(kTipLeft, kTipTop, right, kTipTop, kFrameColor);
	DrawLine(kTipLeft, kTipBottom, right, kTipBottom, kFrameColor);

	//題名(操作のヒントなら前にボタン)
	const Tip& tip = tips_[tipIndex_];
	int x = kTipLeft + kTipPadding;
	int y = kTipTop + kTipPadding;
	const int lineHeight = TextUtil::GetLineHeight(textFont_.Get());
	if (!tip.button.empty())
	{
		ButtonIcon::Draw(x, y + kTextFontSize / 2, tip.button, alpha, buttonFont_.Get(), kButtonFontSize);
		x += ButtonIcon::GetWidth(tip.button, buttonFont_.Get()) + kTipButtonSpace;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	}
	TextUtil::DrawFit(x, y, tip.title.c_str(), kTextColor, textFont_.Get(), right - kTipPadding - x);
	y += lineHeight + kTipGap;

	//本文は文字送りで出した分だけ
	x = kTipLeft + kTipPadding;
	const std::wstring typed = tip.text.substr(0, (std::min)(static_cast<size_t>(tipTypedNum_), tip.text.size()));
	SetDrawArea(kTipLeft, kTipTop, right, kTipBottom);
	size_t lineStart = 0;
	while (lineStart <= typed.size())
	{
		size_t lineEnd = typed.find(L'\n', lineStart);
		if (lineEnd == std::wstring::npos) lineEnd = typed.size();

		const std::wstring line = typed.substr(lineStart, lineEnd - lineStart);
		DrawStringToHandle(x, y, line.c_str(), kTextColor, textFont_.Get());
		y += lineHeight;

		lineStart = lineEnd + 1;
	}
	SetDrawArea(0, 0, Game::kScreenWidth, Game::kScreenHeight);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void StageSelectScene::DrawFeed() const
{
	const int screenWidth = Game::kScreenWidth;
	const int screenHeight = Game::kScreenHeight;
	if (stages_.empty()) return;

	//決定後はカメラが寄っていく
	float scale = kViewScale;
	if (connectFrame_ >= 0)
	{
		const float rate = std::clamp(static_cast<float>(connectFrame_) / kConnectFrame, 0.0f, 1.0f);
		scale = kViewScale + (kConnectScale - kViewScale) * EaseOut(rate);
	}

	//首振り中は前の映像が出ていき、次の映像が反対側から入ってくる
	int panDarkAlpha = 0;
	if (panFrame_ > 0)
	{
		const float rate = 1.0f - static_cast<float>(panFrame_) / kPanFrame;
		const float eased = EaseInOut(rate);
		const float distance = screenWidth * scale;
		DrawView(prevCursor_, -panDir_ * distance * eased, scale);
		DrawView(cursor_, panDir_ * distance * (1.0f - eased), scale);
		panDarkAlpha = static_cast<int>(kPanDarkAlpha * std::sin(rate * DX_PI_F));
	}
	else
	{
		DrawView(cursor_, 0.0f, scale);
	}

	//文字が読めるように少し暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, (std::min)(kViewDarkAlpha + panDarkAlpha, 255));
	DrawBox(0, 0, screenWidth, screenHeight, Game::BlackColor(), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void StageSelectScene::GetViewRect(float offsetX, float scale, float& left, float& top, float& width, float& height) const
{
	const float screenWidth = static_cast<float>(Game::kScreenWidth);
	const float screenHeight = static_cast<float>(Game::kScreenHeight);

	//ゆっくり横に振る
	const float drift = std::sin(viewFrame_ * kViewDriftSpeed) * kViewDriftWidth;
	width = screenWidth * scale;
	height = screenHeight * scale;
	left = (screenWidth - width) * Game::kHalf + drift + offsetX;
	top = (screenHeight - height) * Game::kHalf;
}

void StageSelectScene::DrawView(int index, float offsetX, float scale) const
{
	const int screenWidth = Game::kScreenWidth;
	const int screenHeight = Game::kScreenHeight;
	const int thumb = thumbHandles_[index];

	if (thumb != -1)
	{
		float left = 0.0f, top = 0.0f, width = 0.0f, height = 0.0f;
		GetViewRect(offsetX, scale, left, top, width, height);
		DrawExtendGraph(static_cast<int>(left), static_cast<int>(top),
			static_cast<int>(left + width), static_cast<int>(top + height), thumb, false);
		return;
	}

	const int x = static_cast<int>(offsetX);
	const int font = hudFont_.Get();
	
	DrawStringToHandle(CenterX(kNoSignalText, font, x, x + screenWidth), (screenHeight - kHudFontSize) / 2, kNoSignalText, kHudColor, font);
}

void StageSelectScene::DrawCut() const
{
	if (cutFrame_ <= 0) return;

	//残りが多いほど濃い砂嵐にする
	const int alpha = kCutAlpha * cutFrame_ / kCutFrame;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), true);
	for (int i = 0; i < kCutLineNum; ++i)
	{
		const int y = GetRand(Game::kScreenHeight);
		const int lineHeight = 1 + GetRand(kCutLineMaxHeight);
		const int gray = GetRand(255);
		DrawBox(0, y, Game::kScreenWidth, y + lineHeight, GetColor(gray, gray, gray), true);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void StageSelectScene::DrawSelectGuide() const
{
	//決定後は出さない
	if (connectFrame_ >= 0) return;

	const int right = Game::kScreenWidth - kHudMargin;
	const int bottom = Game::kScreenHeight - kHudMargin;
	const int centerY = bottom - kHudTextOffset - kHudFontSize / 2;

	const int guideWidth = ButtonIcon::GetGuideWidth(kGuideItems, buttonFont_.Get(), smallFont_.Get());
	ButtonIcon::DrawGuide(right - kHudTextOffset - guideWidth, centerY, kGuideItems, 255,
		buttonFont_.Get(), kButtonFontSize, smallFont_.Get(), kDimColor);
}

void StageSelectScene::DrawChannelList() const
{
	const int left = kChannelRight - kChannelWidth;
	const int height = kChannelPadding * 2 + kChannelRowHeight * static_cast<int>(stages_.size());
	const int bottom = kChannelTop + height;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kChannelBackAlpha);
	DrawBox(left, kChannelTop, kChannelRight, bottom, Game::BlackColor(), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawLine(left, kChannelTop, left, bottom, kFrameColor);

	const int hud = hudFont_.Get();
	const int smallFontHandle = smallFont_.Get();
	for (int i = 0; i < static_cast<int>(stages_.size()); ++i)
	{
		const int y = kChannelTop + kChannelPadding + kChannelRowHeight * i;
		const bool isSelected = (i == cursor_);
		const unsigned int color = isSelected ? kHudColor : kDimColor;
		const int hudY = y + (kChannelRowHeight - kHudFontSize) / 2;
		const int smallY = y + (kChannelRowHeight - kSmallFontSize) / 2;

		//選んでいる行は色だけでなく、帯と三角の印でも示す
		if (isSelected)
		{
			DrawBox(left + 1, y, kChannelRight, y + kChannelRowHeight, kSelectColor, true);
			const int markX = left + kChannelPadding;
			const int markY = y + kChannelRowHeight / 2;
			DrawTriangle(markX, markY - kChannelMarkSize / 2, markX, markY + kChannelMarkSize / 2, markX + kChannelMarkSize, markY, kRecColor, true);
		}

		DrawFormatStringToHandle(left + kChannelNumberX, hudY, color, hud, L"CH %02d", i + 1);
		TextUtil::DrawFit(left + kChannelNameX, smallY, stages_[i].name.c_str(), color, smallFontHandle, kChannelNameWidth);

		//湧きのあるステージは最高記録
		if (!stages_[i].spawnPath.empty())
		{
			wchar_t best[32] = {};
			swprintf_s(best, L"BEST %d", sceneManager_.GetSaveData().GetHighScore());
			const int bestWidth = TextUtil::GetWidth(best, hud);
			DrawStringToHandle(kChannelRight - kChannelPadding - bestWidth, hudY, best, color, hud);
		}
	}
}

void StageSelectScene::DrawInfo() const
{
	if (stages_.empty()) return;

	//左が濃く右に消える帯で、映像の上でも読めるようにする
	HorrorUi::DrawFadeBand(0, kInfoBandTop, kInfoBandWidth, kInfoBandBottom - kInfoBandTop, Game::BlackColor(), kInfoBandAlpha, false);

	const StageInfo& stage = stages_[cursor_];
	TextUtil::DrawFit(kInfoX, kInfoTop, stage.name.c_str(), kTextColor, nameFont_.Get(), kDescWidth);

	//説明は文字送り
	const int font = textFont_.Get();
	const int lineHeight = TextUtil::GetLineHeight(font);
	int y = kInfoTop + TextUtil::GetLineHeight(nameFont_.Get()) + kInfoGap;

	SetDrawArea(0, kInfoBandTop, Game::kScreenWidth, kInfoBandBottom);
	const std::wstring& desc = descriptions_[cursor_];
	const size_t typedNum = (std::min)(static_cast<size_t>(typedNum_), desc.size());
	size_t lineStart = 0;
	while (lineStart < typedNum)
	{
		size_t lineEnd = desc.find(L'\n', lineStart);
		if (lineEnd == std::wstring::npos) lineEnd = desc.size();
		const size_t drawEnd = (std::min)(lineEnd, typedNum);

		const std::wstring text = desc.substr(lineStart, drawEnd - lineStart);
		DrawStringToHandle(kInfoX, y, text.c_str(), kTextColor, font);
		y += lineHeight;

		lineStart = lineEnd + 1;
	}
	SetDrawArea(0, 0, Game::kScreenWidth, Game::kScreenHeight);
}

void StageSelectScene::DrawConnect() const
{
	if (connectFrame_ < 0) return;

	//狙いの枠が縮んでいく
	const float rate = EaseOut(std::clamp(static_cast<float>(connectFrame_) / kConnectFrame, 0.0f, 1.0f));
	const int halfWidth = kLockMaxHalfWidth + static_cast<int>((kLockMinHalfWidth - kLockMaxHalfWidth) * rate);
	const int halfHeight = static_cast<int>(halfWidth * kLockAspect);
	const int cx = Game::kScreenWidth / 2;
	const int cy = Game::kScreenHeight / 2;
	DrawCorners(cx - halfWidth, cy - halfHeight, cx + halfWidth, cy + halfHeight, kLockCornerLength, kRecColor);
	DrawLine(cx - kLockCrossSize, cy, cx + kLockCrossSize, cy, kRecColor, 2);
	DrawLine(cx, cy - kLockCrossSize, cx, cy + kLockCrossSize, kRecColor, 2);

	const int font = hudFont_.Get();
	DrawStringToHandle(CenterX(kConnectText, font, 0, Game::kScreenWidth), cy + halfHeight + kConnectTextGap, kConnectText, kRecColor, font);
}

void StageSelectScene::DrawBriefing() const
{
	if (stages_.empty()) return;

	//出てくるときと、始めるボタンを押して消えるとき
	const float rate = std::clamp(static_cast<float>(frame_) / kBriefingFadeFrame, 0.0f, 1.0f);
	float leaveRate = 1.0f;
	if (leaveFrame_ >= 0)
	{
		leaveRate = 1.0f - std::clamp(static_cast<float>(leaveFrame_) / kLeaveFrame, 0.0f, 1.0f);
	}
	const int alpha = static_cast<int>(255 * rate * leaveRate);

	//背景: 選んだステージの白黒の写真を画面いっぱいに出し、文字が読めるよう暗くする
	if (briefingBackHandle_ != -1)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawExtendGraph(0, 0, Game::kScreenWidth, Game::kScreenHeight, briefingBackHandle_, false);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha * kBackDarkAlpha / 255);
		DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), true);

		//下側はヒントとNOW LOADINGがあるので、下に行くほど暗くする
		const int stepHeight = (Game::kScreenHeight - kBottomShadeTop) / kBottomShadeSteps + 1;
		for (int i = 0; i < kBottomShadeSteps; ++i)
		{
			const int top = kBottomShadeTop + stepHeight * i;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha * kBottomShadeMaxAlpha * (i + 1) / kBottomShadeSteps / 255);
			DrawBox(0, top, Game::kScreenWidth, top + stepHeight, Game::BlackColor(), true);
		}
	}

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	const std::wstring number = GetFileNumber(cursor_);
	const wchar_t* name = stages_[cursor_].name.c_str();
	DrawStringToHandle(CenterX(number.c_str(), smallFont_.Get(), 0, Game::kScreenWidth), kBriefingNumberY, number.c_str(), kAccentColor, smallFont_.Get());
	const int nameY = kBriefingNumberY + TextUtil::GetLineHeight(smallFont_.Get());
	const int nameWidth = TextUtil::GetFitWidth(name, nameFont_.Get(), kBriefingNameMaxWidth);
	TextUtil::DrawFit((Game::kScreenWidth - nameWidth) / 2, nameY, name, kTextColor, nameFont_.Get(), kBriefingNameMaxWidth);

	const int lineY = nameY + TextUtil::GetLineHeight(nameFont_.Get()) + kBriefingGap;
	const int centerX = Game::kScreenWidth / 2;
	const int lineHalf = static_cast<int>(kBriefingLineHalfWidth * rate);
	DrawLine(centerX - lineHalf, lineY, centerX + lineHalf, lineY, kAccentColor);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//左下にヒント、右下にNOW LOADING
	DrawTips(alpha);
	DrawLoadStatus(alpha);

	//ヒントの切り替えの操作説明は、ヒントの枠のすぐ下
	ButtonIcon::DrawGuide(kTipLeft, kGuideY + kSmallFontSize / 2, kBriefingGuideItems, alpha,
		buttonFont_.Get(), kButtonFontSize, smallFont_.Get(), kDimColor);
}
