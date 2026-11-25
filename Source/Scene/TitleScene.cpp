#include "TitleScene.h"
#include "DebugScene.h"
#include "StageSelectScene.h"
#include "Game/GameScene.h"
#include "SceneManager.h"
#include "Application.h"
#include "MenuCursor.h"
#include "TextUtil.h"
#include "HorrorUi.h"
#include "Input.h"
#include "Game.h"
#include "SaveData.h"
#include "Stage/Stage.h"
#include "Stage/StageData.h"
#include "CSV.h"
#include "SoundManager.h"
#include "ButtonIcon.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <iterator>

namespace
{
	//タイトル名
	const wchar_t* kTitleLogo = L"CODE:ETERNAL";

	//クレジットのCSV
	const wchar_t* const kCreditPath = L"data/CSV/Credit.csv";

	//クレジットの見た目
	constexpr int kCreditTitleY = 70;
	constexpr int kCreditTopY = 150;
	constexpr int kCreditRowHeight = 34;
	constexpr int kCreditCenterSpace = 24;
	constexpr int kCreditBackAlpha = 225;
	constexpr int kCreditBackY = 646;
	const wchar_t* const kCreditTitle = L"CREDIT";
	const std::vector<ButtonIcon::GuideItem> kCreditBackItems = { { L"B", L"戻る" } };

	//イントロのフレーム数
	constexpr int kIntroFrameCount = 60;

	//メニューの項目の名前
	const wchar_t* const kMenuNames[] =
	{
		L"START",
		L"CREDIT",
		L"QUIT",
#ifdef _DEBUG
		L"DEBUG",
#endif
	};
	constexpr int kMenuNum = static_cast<int>(std::size(kMenuNames));

	//文字
	const wchar_t* const kPressText = L"PRESS ANY BUTTON";
	const wchar_t* const kConnectText = L"CONNECTING";

	//ゲームへ入るときにロゴを消すフレーム数
	constexpr int kConnectFadeFrame = 40;

	//CONNECTINGの明滅の速さ
	constexpr float kConnectBlinkSpeed = 0.2f;
	const std::vector<ButtonIcon::GuideItem> kGuideItems = { { L"UD", L"選択" }, { L"A", L"決定" }, { L"B", L"戻る" } };

	//フォント
	constexpr int kLogoFontSize = 96;
	constexpr int kLogoMaxWidth = 1040;
	constexpr int kLogoFontThick = 6;
	constexpr int kSubFontSize = 22;
	constexpr int kMenuFontSize = 30;
	constexpr int kGuideFontSize = 18;
	constexpr int kFontThick = 3;

	//位置
	constexpr int kLogoBottomY = 318;
	constexpr int kLineY = 330;
	constexpr int kLineHalfWidth = 300;
	constexpr int kPressY = 520;
	constexpr int kMenuY = 480;
	constexpr int kMenuInterval = 50;

	//操作説明は画面の右下に置く
	constexpr int kGuideMarginX = 64;
	constexpr int kGuideY = 638;

	//字間
	constexpr int kMenuSpacing = 8;
	constexpr int kPressSpacing = 10;

	//クレジットの見出しの下の線
	constexpr int kBandWidth = 520;
	constexpr int kBandPadding = 8;
	constexpr int kBandLineAlpha = 150;

	//PRESS ANY BUTTONの左右の細い線
	constexpr int kPressLineLength = 80;
	constexpr int kPressLineSpace = 24;

	//イントロのうち、赤い線が出始める割合
	constexpr float kSubStartRate = 0.6f;

	//ボタン待ちの文字の明滅の速さ
	constexpr float kBlinkSpeed = 0.05f;

	//ロゴのブレ
	constexpr int kShakeChance = 150;
	constexpr int kShakeFrame = 4;
	constexpr int kShakeRange = 6;

	//ブレたときの赤い残像のずれ
	constexpr int kGhostOffsetX = 4;
	constexpr int kGhostAlpha = 140;

	//ロゴの後ろの赤いにじみ
	constexpr int kGlowOffset = 3;
	constexpr int kGlowAlpha = 40;

	//切れかけの電灯のようなロゴのちらつき
	constexpr int kLogoFlickerChance = 200;
	constexpr int kLogoFlickerFrame = 6;
	constexpr int kLogoFlickerAlpha = 90;

	//色
	const unsigned int kBackColor = GetColor(8, 6, 6);
	const unsigned int kAccentColor = GetColor(150, 10, 10);
	const unsigned int kLogoColor = GetColor(215, 210, 200);
	const unsigned int kDimColor = GetColor(215, 210, 200);
	const unsigned int kGlowColor = GetColor(120, 0, 0);

	//----- 背景の監視カメラ -----

	//ステージ一覧
	const wchar_t* const kStageListPath = L"data/CSV/StageList.csv";

	//ステージの床面の中心を合わせる位置
	const Vector3 kStageCenterPos = { 0.0f, 0.0f, 0.0f };

	//監視カメラを置くマス。この順に切り替える
	struct CamCell { float x; float y; };
	constexpr CamCell kCamCells[] =
	{
		{ 1.0f, 1.0f },
		{ 18.0f, 14.0f },
		{ 18.0f, 1.0f },
		{ 1.0f, 14.0f },
	};

	//首を振る中心のマス
	constexpr float kViewCenterCellX = 9.5f;
	constexpr float kViewCenterCellY = 7.5f;

	//監視カメラの床からの高さ
	constexpr float kCamHeightCells = 5.0f;

	//CSVで置いたカメラが見る先の床からの高さ
	constexpr float kLookHeightCells = 0.5f;

	//首振り1往復にかけるフレーム数
	constexpr int kCamSwingFrame = 720;

	//首を振る角度
	constexpr float kCamSwingAngle = 0.35f;

	//カメラの設定
	constexpr float kCamFov = DX_PI_F / 3.0f;
	constexpr float kCamNear = 10.0f;
	constexpr float kCamFar = 10000.0f;

	//ライトの下向きの強さ
	constexpr float kLightDownY = -1.8f;

	//映像の色味
	constexpr int kMonoCb = -15;
	constexpr int kMonoCr = -25;

	//文字を読みやすくするために映像を暗くする濃さ
	constexpr int kViewDarkAlpha = 110;

	//切り替えの砂嵐
	constexpr int kCutFrame = 12;
	constexpr int kCutLineNum = 60;
	constexpr int kCutLineMaxHeight = 6;
	constexpr int kCutAlpha = 200;

	//操作説明のボタンの文字の大きさ
	constexpr int kHudFontSize = 20;

	/// <summary>
	/// 中央寄せの左端
	/// </summary>
	int CenterX(const wchar_t* text, int font)
	{
		const int width = GetDrawStringWidthToHandle(text, static_cast<int>(wcslen(text)), font);
		return (Game::kScreenWidth - width) / 2;
	}
}

TitleScene::TitleScene(SceneManager& sceneManager) :
	Scene(sceneManager),
	update_(&TitleScene::IntroUpdate)
{
}

TitleScene::~TitleScene()
{
	if (viewScreen_ != -1)
	{
		DeleteGraph(viewScreen_);
	}

	ResetFog();
}

void TitleScene::Init()
{
	nextScene_ = nullptr;

	//見た目の準備
	CreateFonts();
	cursorBar_.Init();

	//クレジット
	LoadCredits();

	//背景のステージ
	InitStageView();

	//真っ暗からフェードインする
	fade_.StartFadeIn();
}

void TitleScene::Update()
{
	fade_.Update();

	//演出はフェード中も動かす
	UpdateEffect();

	//カーソルを選んでいる項目へ寄せる
	const float cursorY = static_cast<float>(kMenuY + kMenuInterval * cursor_ + kMenuFontSize / 2);
	cursorBar_.SetTarget(Game::kScreenWidth * 0.5f, cursorY);
	cursorBar_.Update();

	//真っ暗になったら次のシーンに進む
	if (fade_.IsFadeOutEnd())
	{
		sceneManager_.ChangeScene(nextScene_);
		return;
	}

	//フェード中は操作できない
	if (fade_.IsFading()) return;

	//状態ごとの更新
	(this->*update_)();
}

void TitleScene::Draw()
{
	//背景
	if (pStage_)
	{
		DrawStageView();
		DrawCut();
	}
	else
	{
		DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, kBackColor, true);
	}

	//タイトル名の描画
	DrawLogo();

	//状態ごとの表示
	if (state_ == TitleState::Press)
	{
		DrawPress();
	}
	else if (state_ == TitleState::Menu)
	{
		DrawMenu();
		DrawGuide();
	}
	else if (state_ == TitleState::Credit)
	{
		DrawCredit();
	}
	else if (state_ == TitleState::Connect)
	{
		DrawConnect();
	}

	//画面のざらつきは文字の上に重ねる
	noise_.Draw();

	//フェードの描画
	fade_.Draw();
}

void TitleScene::IntroUpdate()
{
	//カウントを進める
	introFrameCount_++;

	//イントロが終わったら次の状態に移る
	if (introFrameCount_ > kIntroFrameCount || Input::GetInstance().IsAnyTriggered())
	{
		state_ = TitleState::Press;
		update_ = &TitleScene::PressUpdate;
	}
}

void TitleScene::PressUpdate()
{
	//ボタンをどれか押したら次の状態に移る
	if (Input::GetInstance().IsAnyTriggered())
	{
		state_ = TitleState::Menu;
		update_ = &TitleScene::MenuUpdate;
	}
}

void TitleScene::MenuUpdate()
{
	//戻るボタンでPress状態に戻る
	if (Input::GetInstance().IsTriggered("back"))
	{
		state_ = TitleState::Press;
		update_ = &TitleScene::PressUpdate;
		cursor_ = 0;
		return;
	}

	//カーソルの移動
	cursor_ = MoveMenuCursor(cursor_, kMenuNum);

	if (Input::GetInstance().IsTriggered("next"))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::Decide);

		switch (static_cast<MenuItem>(cursor_))
		{
		case MenuItem::Start:
			//初めて遊ぶときは、映しているステージへカメラから入る
			if (StartConnect()) break;

			//ゲームシーンに遷移
			nextScene_ = std::make_shared<StageSelectScene>(sceneManager_);
			fade_.StartFadeOut();
			break;
		case MenuItem::Credit:
			//クレジットを開く
			state_ = TitleState::Credit;
			update_ = &TitleScene::CreditUpdate;
			break;
		case MenuItem::Quit:
			//アプリケーションを終了する
			Application::GetInstance().SetRequestedEnd();
			break;
#ifdef _DEBUG
		case MenuItem::Debug:
			//デバッグシーンに遷移
			nextScene_ = std::make_shared<DebugScene>(sceneManager_);
			fade_.StartFadeOut();
			break;
#endif
		}
	}
}

bool TitleScene::StartConnect()
{
	//背景のステージがあり、まだ一度も遊んでいないときだけ
	if (!pStage_ || !hasStartStage_) return false;
	if (!sceneManager_.GetSaveData().GetLastStageId().empty()) return false;

	//裏でGameSceneを作成し、読み込みを始める
	pGameScene_ = std::make_shared<GameScene>(sceneManager_, startStage_);
	pGameScene_->StartLoad();

	//スタートの部屋を映す1台目に切り替える
	if (camIndex_ != 0)
	{
		camIndex_ = 0;
		camFrame_ = 0;
		cutFrame_ = kCutFrame;
	}

	connectFrame_ = 0;
	state_ = TitleState::Connect;
	update_ = &TitleScene::ConnectUpdate;
	return true;
}

void TitleScene::ConnectUpdate()
{
	if (!pGameScene_) return;

	//ロゴが消え切って、読み込みが終わるまで待つ
	connectFrame_++;
	if (connectFrame_ < kConnectFadeFrame) return;
	if (!pGameScene_->IsLoadFinished()) return;

	//今の監視カメラの位置から、プレイヤーのカメラへ寄せる
	pGameScene_->Prepare();
	pGameScene_->SetOpening(camPos_, camTarget_);
	sceneManager_.ChangeScene(pGameScene_);
	pGameScene_ = nullptr;
}

void TitleScene::CreditUpdate()
{
	//決定か戻るでメニューに戻る
	if (Input::GetInstance().IsTriggered("next") || Input::GetInstance().IsTriggered("back"))
	{
		state_ = TitleState::Menu;
		update_ = &TitleScene::MenuUpdate;
	}
}

void TitleScene::LoadCredits()
{
	credits_.clear();
	const CSV::Table csv = CSV::Read(kCreditPath);
	if (csv.empty()) return;

	const int roleCol = CSV::FindColumn(csv, "Role");
	const int nameCol = CSV::FindColumn(csv, "Name");

	//2行目からが1行ずつのクレジット
	for (size_t i = 1; i < csv.size(); ++i)
	{
		CreditRow row;
		row.role = CSV::ToWString(CSV::GetCell(csv[i], roleCol));
		row.name = CSV::ToWString(CSV::GetCell(csv[i], nameCol));
		credits_.push_back(row);
	}
}

void TitleScene::DrawCredit() const
{
	//背景を暗くして上に重ねる
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kCreditBackAlpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, kBackColor, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//見出しと赤い線
	const int titleFont = menuFont_.Get();
	const int titleWidth = HorrorUi::GetSpacedWidth(kCreditTitle, titleFont, kMenuSpacing);
	HorrorUi::DrawSpacedString((Game::kScreenWidth - titleWidth) / 2, kCreditTitleY, kCreditTitle, kLogoColor, titleFont, kMenuSpacing);
	const int lineY = kCreditTitleY + kMenuFontSize + kBandPadding;
	HorrorUi::DrawFadeBand((Game::kScreenWidth - kBandWidth) / 2, lineY, kBandWidth, 1, kAccentColor, kBandLineAlpha, true);

	//役割は真ん中の左に右寄せ、名前は真ん中の右に左寄せで並べる
	const int font = subFont_.Get();
	const int centerX = Game::kScreenWidth / 2;
	for (size_t i = 0; i < credits_.size(); ++i)
	{
		const CreditRow& row = credits_[i];
		const int y = kCreditTopY + static_cast<int>(i) * kCreditRowHeight;
		if (!row.role.empty())
		{
			const int roleWidth = TextUtil::GetWidth(row.role.c_str(), font);
			DrawStringToHandle(centerX - kCreditCenterSpace - roleWidth, y, row.role.c_str(), kDimColor, font);
			DrawStringToHandle(centerX + kCreditCenterSpace, y, row.name.c_str(), kLogoColor, font);
		}
		else if (!row.name.empty())
		{
			//役割が無い行は真ん中に置く(注意書きなど)
			const int nameWidth = TextUtil::GetWidth(row.name.c_str(), font);
			DrawStringToHandle(centerX - nameWidth / 2, y, row.name.c_str(), kDimColor, font);
		}
	}

	//戻り方
	const int guideFont = guideFont_.Get();
	const int x = Game::kScreenWidth - kGuideMarginX - ButtonIcon::GetGuideWidth(kCreditBackItems, hudFont_.Get(), guideFont);
	ButtonIcon::DrawGuide(x, kCreditBackY + kGuideFontSize / 2, kCreditBackItems, 255, hudFont_.Get(), kHudFontSize, guideFont, kDimColor);
}

void TitleScene::CreateFonts()
{
	//ロゴは横幅に収まらなければ小さく作り直す
	int logoSize = kLogoFontSize;
	logoFont_.Create(logoSize, kLogoFontThick, GameFont::kLatin);
	const int logoWidth = TextUtil::GetWidth(kTitleLogo, logoFont_.Get());
	if (logoWidth > kLogoMaxWidth)
	{
		logoSize = logoSize * kLogoMaxWidth / logoWidth;
		logoFont_.Delete();
		logoFont_.Create(logoSize, kLogoFontThick, GameFont::kLatin);
	}
	logoY_ = kLogoBottomY - logoSize;

	subFont_.Create(kSubFontSize, kFontThick, GameFont::kLatin);
	menuFont_.Create(kMenuFontSize, kFontThick, GameFont::kLatin);
	hudFont_.Create(kHudFontSize, kFontThick, GameFont::kLatin);
	guideFont_.Create(kGuideFontSize, kFontThick);
}

void TitleScene::UpdateEffect()
{
	effectFrame_++;
	noise_.Update();
	UpdateCamera();

	//ロゴのブレ
	if (shakeFrame_ > 0)
	{
		shakeFrame_--;
	}
	else if (state_ != TitleState::Intro && GetRand(kShakeChance) == 0)
	{
		shakeFrame_ = kShakeFrame;
		shakeX_ = GetRand(kShakeRange) - kShakeRange / 2;
		shakeY_ = GetRand(kShakeRange) - kShakeRange / 2;
	}

	//ロゴのちらつき
	if (logoFlickerFrame_ > 0)
	{
		logoFlickerFrame_--;
	}
	else if (state_ != TitleState::Intro && GetRand(kLogoFlickerChance) == 0)
	{
		logoFlickerFrame_ = kLogoFlickerFrame;
	}
}

void TitleScene::DrawLogo() const
{
	//イントロ中は少しずつ出す
	float rate = 1.0f;
	if (state_ == TitleState::Intro)
	{
		rate = std::clamp(static_cast<float>(introFrameCount_) / kIntroFrameCount, 0.0f, 1.0f);
	}
	else if (state_ == TitleState::Connect)
	{
		rate = std::clamp(1.0f - static_cast<float>(connectFrame_) / kConnectFadeFrame, 0.0f, 1.0f);
	}
	int alpha = static_cast<int>(255 * rate * rate);

	//ちらつき中は1フレームおきに暗くする
	if (logoFlickerFrame_ > 0 && logoFlickerFrame_ % 2 == 0)
	{
		alpha = (std::min)(alpha, kLogoFlickerAlpha);
	}

	const int font = logoFont_.Get();
	int x = CenterX(kTitleLogo, font);
	int y = logoY_;
	const bool isShaking = shakeFrame_ > 0;
	if (isShaking)
	{
		x += shakeX_;
		y += shakeY_;
	}

	//後ろに赤いにじみを上下左右にずらして重ねる
	SetDrawBlendMode(DX_BLENDMODE_ADD, kGlowAlpha * alpha / 255);
	DrawStringToHandle(x - kGlowOffset, y, kTitleLogo, kGlowColor, font);
	DrawStringToHandle(x + kGlowOffset, y, kTitleLogo, kGlowColor, font);
	DrawStringToHandle(x, y - kGlowOffset, kTitleLogo, kGlowColor, font);
	DrawStringToHandle(x, y + kGlowOffset, kTitleLogo, kGlowColor, font);

	//ブレ中は赤い残像を加算で重ねる
	if (isShaking)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, kGhostAlpha);
		DrawStringToHandle(x + kGhostOffsetX, y, kTitleLogo, kAccentColor, font);
	}

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawStringToHandle(x, y, kTitleLogo, kLogoColor, font);

	//赤い線はイントロの後半から出す
	float subRate = 1.0f;
	if (state_ == TitleState::Intro)
	{
		subRate = std::clamp((rate - kSubStartRate) / (1.0f - kSubStartRate), 0.0f, 1.0f);
	}
	else if (state_ == TitleState::Connect)
	{
		subRate = rate;
	}

	//線は中央から左右に伸ばす
	const int lineHalf = static_cast<int>(kLineHalfWidth * subRate);
	const int centerX = Game::kScreenWidth / 2;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	DrawLine(centerX - lineHalf, kLineY, centerX + lineHalf, kLineY, kAccentColor, 2);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TitleScene::DrawPress() const
{
	//sinで0～1を行き来させて、ゆっくり明滅させる
	const float wave = (std::sin(effectFrame_ * kBlinkSpeed) + 1.0f) * Game::kHalf;
	const int font = menuFont_.Get();
	const int width = HorrorUi::GetSpacedWidth(kPressText, font, kPressSpacing);
	const int x = (Game::kScreenWidth - width) / 2;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * wave));
	HorrorUi::DrawSpacedString(x, kPressY, kPressText, kLogoColor, font, kPressSpacing);

	//左右に細い赤線
	const int lineY = kPressY + kMenuFontSize / 2;
	const int leftEnd = x - kPressLineSpace;
	const int rightStart = x + width + kPressLineSpace;
	DrawLine(leftEnd - kPressLineLength, lineY, leftEnd, lineY, kAccentColor);
	DrawLine(rightStart, lineY, rightStart + kPressLineLength, lineY, kAccentColor);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TitleScene::DrawMenu() const
{
	const int font = menuFont_.Get();
	cursorBar_.Draw();
	for (int i = 0; i < kMenuNum; ++i)
	{
		const int width = HorrorUi::GetSpacedWidth(kMenuNames[i], font, kMenuSpacing);
		const int x = (Game::kScreenWidth - width) / 2;
		const int y = kMenuY + kMenuInterval * i;
		const bool isSelected = (i == cursor_);

		HorrorUi::DrawSpacedString(x, y, kMenuNames[i], isSelected ? kLogoColor : kDimColor, font, kMenuSpacing);
	}
}

void TitleScene::DrawConnect() const
{
	const float wave = (std::sin(effectFrame_ * kConnectBlinkSpeed) + 1.0f) * Game::kHalf;
	const int font = menuFont_.Get();
	const int width = HorrorUi::GetSpacedWidth(kConnectText, font, kPressSpacing);
	const int x = (Game::kScreenWidth - width) / 2;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * wave));
	HorrorUi::DrawSpacedString(x, kPressY, kConnectText, kLogoColor, font, kPressSpacing);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TitleScene::DrawGuide() const
{
	const int font = guideFont_.Get();
	const int x = Game::kScreenWidth - kGuideMarginX - ButtonIcon::GetGuideWidth(kGuideItems, hudFont_.Get(), font);
	ButtonIcon::DrawGuide(x, kGuideY + kGuideFontSize / 2, kGuideItems, 255, hudFont_.Get(), kHudFontSize, font, kDimColor);
}

void TitleScene::InitStageView()
{
	pStage_ = nullptr;
	camPositions_.clear();
	camLooks_.clear();

	//前回遊んだステージを探す。無ければステージセレクトの先頭にする
	const std::vector<StageInfo> stages = LoadStageList(kStageListPath);
	const std::string& lastId = sceneManager_.GetSaveData().GetLastStageId();
	const StageInfo* pInfo = nullptr;
	for (const StageInfo& stage : stages)
	{
		if (stage.id == lastId)
		{
			pInfo = &stage;
			break;
		}
	}
	if (!pInfo)
	{
		for (const StageInfo& stage : stages)
		{
			if (!stage.isSelectable) continue;
			pInfo = &stage;
			break;
		}
	}
	if (!pInfo) return;
	startStage_ = *pInfo;
	hasStartStage_ = true;

	//ステージだけを読み込む
	pStage_ = std::make_shared<Stage>();
	pStage_->SetCollisionModelPath(pInfo->collisionModelPath);
	pStage_->SetDrawModelPath(pInfo->drawModelPath);
	pStage_->Init();
	pStage_->PlaceCenterAt(kStageCenterPos);

	//ステージのフォグをそのまま使う
	const StageData stageData = LoadStageData(*pInfo);
	if (stageData.hasFog)
	{
		SetBackgroundColor(stageData.fogColorR, stageData.fogColorG, stageData.fogColorB);
		SetFogEnable(TRUE);
		SetFogColor(stageData.fogColorR, stageData.fogColorG, stageData.fogColorB);
		SetFogStartEnd(stageData.fogStartCells * pStage_->GetCellSize(), stageData.fogEndCells * pStage_->GetCellSize());
	}
	else
	{
		ResetFog();
	}

	//監視カメラの位置と見る先。CSVが無ければ四隅の上から真ん中を見る
	const float cellSize = pStage_->GetCellSize();
	if (!stageData.titleCameras.empty())
	{
		for (const TitleCamera& camera : stageData.titleCameras)
		{
			Vector3 pos = pStage_->CellToWorld(camera.pos.x, camera.pos.y);
			pos.y += camera.height * cellSize;
			camPositions_.push_back(pos);

			Vector3 look = pStage_->CellToWorld(camera.look.x, camera.look.y);
			look.y += kLookHeightCells * cellSize;
			camLooks_.push_back(look);
		}
	}
	else
	{
		const Vector3 center = pStage_->CellToWorld(kViewCenterCellX, kViewCenterCellY);
		for (const CamCell& cell : kCamCells)
		{
			Vector3 pos = pStage_->CellToWorld(cell.x, cell.y);
			pos.y += kCamHeightCells * cellSize;
			camPositions_.push_back(pos);
			camLooks_.push_back(center);
		}
	}

	//ステージを描いてから色を変えるための画面
	if (viewScreen_ == -1)
	{
		viewScreen_ = MakeScreen(Game::kScreenWidth, Game::kScreenHeight, false);
	}

	camIndex_ = 0;
	camFrame_ = 0;
	cutFrame_ = 0;
	UpdateCamera();
}

void TitleScene::UpdateCamera()
{
	if (camPositions_.empty()) return;

	if (cutFrame_ > 0) cutFrame_--;

	//首振りが1往復したら次のカメラに切り替える
	camFrame_++;
	if (camFrame_ >= kCamSwingFrame && state_ != TitleState::Connect)
	{
		camFrame_ = 0;
		camIndex_ = (camIndex_ + 1) % static_cast<int>(camPositions_.size());
		cutFrame_ = kCutFrame;
	}

	camPos_ = camPositions_[camIndex_];

	//ステージの真ん中を向いた方向を、sinでゆっくり左右に振る
	//sinは端で遅くなるので、端で止まってから戻るように見える
	const float rate = static_cast<float>(camFrame_) / kCamSwingFrame;
	const float angle = std::sin(rate * DX_TWO_PI_F) * kCamSwingAngle;
	const Vector3& look = camLooks_[camIndex_];
	const float toX = look.x - camPos_.x;
	const float toZ = look.z - camPos_.z;
	const float c = std::cos(angle);
	const float s = std::sin(angle);
	camTarget_ = Vector3(camPos_.x + toX * c - toZ * s, look.y, camPos_.z + toX * s + toZ * c);
}

void TitleScene::DrawStageView()
{
	//別の画面にステージを描く
	SetDrawScreen(viewScreen_);
	ClearDrawScreen();

	SetCameraPositionAndTarget_UpVecY(camPos_.ToDxlibVector(), camTarget_.ToDxlibVector());
	SetupCamera_Perspective(kCamFov);
	SetCameraNearFar(kCamNear, kCamFar);

	//ライトはカメラの向きに合わせて斜め上から当てる
	Vector3 lightDir = (camTarget_ - camPos_).Normalize();
	lightDir.y = kLightDownY;
	SetLightDirection(lightDir.Normalize().ToDxlibVector());

	pStage_->Draw();

	//裏画面に戻して、白黒にした映像を貼る
	SetDrawScreen(DX_SCREEN_BACK);
	GraphFilter(viewScreen_, DX_GRAPH_FILTER_MONO, kMonoCb, kMonoCr);
	DrawGraph(0, 0, viewScreen_, FALSE);

	//文字が読めるように少し暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kViewDarkAlpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TitleScene::DrawCut() const
{
	if (cutFrame_ <= 0) return;

	//残りが多いほど濃い砂嵐にする
	const int alpha = kCutAlpha * cutFrame_ / kCutFrame;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), true);
	for (int i = 0; i < kCutLineNum; ++i)
	{
		const int y = GetRand(Game::kScreenHeight);
		const int h = 1 + GetRand(kCutLineMaxHeight);
		const int gray = GetRand(255);
		DrawBox(0, y, Game::kScreenWidth, y + h, GetColor(gray, gray, gray), true);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TitleScene::ResetFog() const
{
	SetFogEnable(FALSE);
	SetBackgroundColor(0, 0, 0);
}
