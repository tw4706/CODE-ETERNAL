#include "Result.h"
#include "Game.h"
#include "Input.h"
#include "SoundManager.h"
#include "ButtonIcon.h"
#include "LabelImage.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <string>

namespace
{
	//ランクの画像(S,A,B,Cの順)
	const wchar_t* const kRankImagePaths[] =
	{
		L"data/UI/scoreAttack_s.png",
		L"data/UI/scoreAttack_a.png",
		L"data/UI/scoreAttack_b.png",
		L"data/UI/scoreAttack_c.png",
	};

	//見出しの画像
	const wchar_t* const kTitleImagePath = L"data/UI/result.png";

	//表のラベルの画像
	const wchar_t* const kLabelImagePaths[] =
	{
		L"data/UI/kill.png",
		L"data/UI/maxCombo.png",
		L"data/UI/totalScore.png",
		L"data/UI/highScore.png",
	};

	//NEW RECORDの札と、ランクの上のRANKの画像
	const wchar_t* const kNewRecordImagePath = L"data/UI/newRecord.png";
	const wchar_t* const kRankLabelImagePath = L"data/UI/rank.png";

	//画像を表示する高さ
	constexpr int kTitleImageHeight = 44;
	constexpr int kLabelImageHeight = 22;
	constexpr int kNewRecordImageHeight = 22;

	//NEW RECORDの札の画像は、表の一番下の線からこれだけ下に置く
	constexpr int kNewRecordImageGap = 8;

	//文字
	const wchar_t* const kTimeUpText = L"TIME UP";
	const wchar_t* const kGameOverText = L"GAME OVER";
	const wchar_t* const kRankLabelText = L"RANK";
	const wchar_t* const kNewRecordText = L"NEW RECORD";
	const std::vector<ButtonIcon::GuideItem> kGuideItems = { { L"B", L"ステージ選択" }, { L"A", L"リスタート" } };

	//フォントの大きさと太さ
	constexpr int kLabelFontSize = 18;
	constexpr int kValueFontSize = 28;
	constexpr int kBigValueFontSize = 38;
	constexpr int kGuideFontSize = 20;
	constexpr int kFontThick = 3;

	//背景
	constexpr int kBlurPixel = 32;
	constexpr int kBlurParam = 1400;
	constexpr int kBackDarkAlpha = 130;

	//左に出すプレイヤーのモデル
	const wchar_t* const kPlayerModelPath = L"Data/MV1/Player.mv1";
	constexpr float kModelScale = 1.0f;
	constexpr float kModelYaw = -0.45f;				//少し表の方を向ける(ラジアン)
	constexpr float kModelFadeTime = 0.6f;			//開いてから出きるまでの時間

	//プレイヤーのモデルを描く画面
	constexpr int kModelScreenX = 250;				//画面上でモデルが立つ横の位置
	constexpr int kModelScreenWidth = 500;

	//プレイヤーのモデルを映すカメラ
	constexpr float kModelCameraFov = 30.0f * DX_PI_F / 180.0f;
	constexpr float kModelCameraDistance = 460.0f;
	constexpr float kModelLookY = 90.0f;			//見る高さ
	constexpr float kModelCameraNear = 10.0f;
	constexpr float kModelCameraFar = 2000.0f;
	const VECTOR kModelLightDir = VGet(0.4f, -0.5f, 1.0f);

	//見出し
	constexpr int kTableLeft = 406;
	constexpr int kTableRight = 872;
	constexpr int kTitleCenterY = 203;
	constexpr int kSubTitleY = 152;

	//表
	constexpr int kRowLines[] = { 265, 327, 387, 457, 519 };
	constexpr int kRowNum = 4;
	constexpr int kLabelX = 440;
	constexpr int kValueRightX = 840;
	constexpr int kLineAlpha = 140;
	constexpr int kRowSlide = 30;			//行が出るときに右からずれてくる量
	constexpr float kRowFadeTime = 0.25f;	//行が出きるまでの時間

	//NEW RECORDの札
	constexpr int kNewRecordGap = 12;
	constexpr float kNewRecordDelay = 0.15f;		//行が出てから札が出るまで
	constexpr float kNewRecordPopTime = 0.2f;		//縮みきるまでの時間
	constexpr float kNewRecordStartScale = 2.5f;	//出始めの拡大率
	constexpr float kBlinkSpeed = 6.0f;				//点滅の速さ
	constexpr int kBlinkMinAlpha = 150;				//点滅で一番薄いときの濃さ

	//ランク(右の画像)
	constexpr float kRankCenterX = 1037.0f;
	constexpr float kRankCenterY = 392.0f;
	constexpr int kRankLabelY = 250;		//画像の上に出すRANKの文字
	constexpr double kRankImageScale = 1.0;	//ランク画像(512x512)の拡大率

	//ランクの叩きつけ
	constexpr float kRankDropTime = 0.16f;		//叩きつけるまでの時間
	constexpr float kRankSettleTime = 0.2f;		//縮みすぎから戻るまでの時間
	constexpr double kRankStartScale = 2.4;		//出始めの拡大率
	constexpr double kRankSquashScale = 0.9;	//叩きつけた瞬間の拡大率

	//カウントアップ中に音を鳴らす間隔
	constexpr float kCountSeInterval = 0.06f;

	//下の操作説明
	constexpr int kGuideY = 664;

	//出てくる時間と、数え上げの時間
	constexpr float kKillStartTime = 0.3f;
	constexpr float kKillDuration = 0.5f;
	constexpr float kComboStartTime = 0.9f;
	constexpr float kComboDuration = 0.5f;
	constexpr float kScoreStartTime = 1.5f;
	constexpr float kScoreDuration = 1.2f;
	constexpr float kHighScoreTime = 2.9f;
	constexpr float kRankTime = 3.3f;
	constexpr float kRankImpactTime = kRankTime + kRankDropTime;	//ランクを叩きつける瞬間
	constexpr float kMenuTime = 3.8f;

	//色
	const unsigned int kTitleColor = GetColor(238, 234, 228);
	const unsigned int kLabelColor = GetColor(200, 196, 190);
	const unsigned int kValueColor = GetColor(238, 234, 228);
	const unsigned int kLineColor = GetColor(160, 155, 150);
	const unsigned int kRedColor = GetColor(200, 30, 30);

	/// <summary>
	/// 終わりに近づくほどゆっくりになる補間
	/// </summary>
	float EaseOut(float rate)
	{
		return 1.0f - (1.0f - rate) * (1.0f - rate);
	}

	/// <summary>
	/// 前のフレームから今のフレームの間にtimeを通り過ぎたかどうか
	/// </summary>
	bool IsCrossed(float prevTime, float nowTime, float time)
	{
		return prevTime < time && time <= nowTime;
	}

	/// <summary>
	/// 3桁ごとにカンマを入れた数字
	/// </summary>
	std::wstring FormatNumber(int value)
	{
		std::wstring digits = std::to_wstring((std::max)(value, 0));
		for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3)
		{
			digits.insert(static_cast<size_t>(i), L",");
		}
		return digits;
	}

	/// <summary>
	/// 文字の幅
	/// </summary>
	int GetWidth(const wchar_t* text, int font)
	{
		return GetDrawStringWidthToHandle(text, static_cast<int>(wcslen(text)), font);
	}
}

Result::Result()
{
}

Result::~Result()
{
	if (backHandle_ != -1) DeleteGraph(backHandle_);
	if (modelScreen_ != -1) DeleteGraph(modelScreen_);
	for (int& handle : rankHandles_)
	{
		if (handle != -1) DeleteGraph(handle);
	}
	if (titleHandle_ != -1) DeleteGraph(titleHandle_);
	if (newRecordHandle_ != -1) DeleteGraph(newRecordHandle_);
	if (rankLabelHandle_ != -1) DeleteGraph(rankLabelHandle_);
	for (int& handle : labelHandles_)
	{
		if (handle != -1) DeleteGraph(handle);
	}
}

void Result::Init(const RankBorder& rankBorder)
{
	rankBorder_ = rankBorder;
	isOpen_ = false;

	//フォントと画像は最初の1回だけ作る
	labelFontHandle_.Create(kLabelFontSize, kFontThick, GameFont::kLatin);
	valueFontHandle_.Create(kValueFontSize, kFontThick, GameFont::kLatin);
	bigValueFontHandle_.Create(kBigValueFontSize, kFontThick, GameFont::kLatin);
	guideFontHandle_.Create(kGuideFontSize, kFontThick);

	//プレイヤーのモデルは最初の1回だけ読み込む
	if (resultPlayerModel_.GetHandle() == -1)
	{
		resultPlayerModel_.Load(kPlayerModelPath);
		resultPlayerAnimation_.Init(resultPlayerModel_.GetHandle());
		resultPlayerAnimation_.RegisterAnimName(Animation::AnimationState::Standing, L"Player|Standing");
		resultPlayerAnimation_.ChangeState(Animation::AnimationState::Standing);
		resultPlayerModel_.SetMatrix(Matrix4x4::Scale(kModelScale, kModelScale, kModelScale) * Matrix4x4::RotateY(kModelYaw));
	}

	//プレイヤーのモデルを描く透明つきの画面
	if (modelScreen_ == -1)
	{
		modelScreen_ = MakeScreen(kModelScreenWidth, Game::kScreenHeight, true);
	}

	for (int i = 0; i < static_cast<int>(Rank::None); ++i)
	{
		if (rankHandles_[i] == -1)
		{
			rankHandles_[i] = LoadGraph(kRankImagePaths[i]);
		}
	}

	//見出しとラベルの画像は、表示する高さに縮めて読み込む
	if (titleHandle_ == -1)
	{
		titleHandle_ = LabelImage::Load(kTitleImagePath, kTitleImageHeight);
	}
	for (int i = 0; i < static_cast<int>(std::size(labelHandles_)); ++i)
	{
		if (labelHandles_[i] == -1)
		{
			labelHandles_[i] = LabelImage::Load(kLabelImagePaths[i], kLabelImageHeight);
		}
	}
	if (newRecordHandle_ == -1)
	{
		newRecordHandle_ = LabelImage::Load(kNewRecordImagePath, kNewRecordImageHeight);
	}
	if (rankLabelHandle_ == -1)
	{
		rankLabelHandle_ = LabelImage::Load(kRankLabelImagePath, kLabelImageHeight);
	}
}

void Result::Open(bool isTimeUp, int score, int killCount, int maxCombo, int prevHighScore)
{
	isOpen_ = true;
	isTimeUp_ = isTimeUp;
	score_ = score;
	killCount_ = killCount;
	maxCombo_ = maxCombo;
	prevHighScore_ = prevHighScore;
	elapsedTime_ = 0.0f;

	//次の描画で背景を写し取り直す
	isCaptured_ = false;

	//立ち姿を最初から流す
	resultPlayerAnimation_.SetProgress(0.0f);
}

Result::Choice Result::Update(float deltaTime)
{
	if (!isOpen_) return Choice::None;

	resultPlayerAnimation_.Update(deltaTime);

	const Input& input = Input::GetInstance();

	//時間は数え終わったあとも進める
	const float prevTime = elapsedTime_;
	elapsedTime_ += deltaTime;

	//カウントアップ中は決定ボタンで飛ばす
	if (prevTime < kMenuTime)
	{
		bool isSkipped = false;
		if (input.IsTriggered("next"))
		{
			//ランクの叩きつけ前なら叩きつけの瞬間まで、後ならメニューまで飛ばす
			elapsedTime_ = (elapsedTime_ < kRankImpactTime) ? kRankImpactTime : (std::max)(elapsedTime_, kMenuTime);
			isSkipped = true;
		}
		PlayTimelineSe(prevTime, isSkipped);
		return Choice::None;
	}

	//決定でリスタート、戻るでステージ選択
	if (input.IsTriggered("next"))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::Decide);
		return Choice::Retry;
	}
	if (input.IsTriggered("back"))
	{
		SoundManager::GetInstance().PlaySe(SoundManager::SeType::Cancel);
		return Choice::StageSelect;
	}

	return Choice::None;
}

void Result::Draw()
{
	if (!isOpen_) return;

	//開いた直後の画面をぼかして背景にする
	CaptureBackground();
	if (backHandle_ != -1)
	{
		DrawGraph(0, 0, backHandle_, false);
	}
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kBackDarkAlpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//左のプレイヤー
	DrawPlayerModel();

	//見出し。上に小さく、どう終わったか
	const int centerX = (kTableLeft + kTableRight) / 2;
	const wchar_t* subTitle = isTimeUp_ ? kTimeUpText : kGameOverText;
	DrawStringToHandle(centerX - GetWidth(subTitle, labelFontHandle_.Get()) / 2, kSubTitleY, subTitle, kRedColor, labelFontHandle_.Get());
	DrawRotaGraph(centerX, kTitleCenterY, 1.0, 0.0, titleHandle_, true);

	DrawTable();
	DrawRank();
	DrawGuide();
}

void Result::CaptureBackground()
{
	if (isCaptured_) return;

	if (backHandle_ == -1)
	{
		backHandle_ = MakeGraph(Game::kScreenWidth, Game::kScreenHeight);
	}
	if (backHandle_ != -1)
	{
		GetDrawScreenGraph(0, 0, Game::kScreenWidth, Game::kScreenHeight, backHandle_);
		GraphFilter(backHandle_, DX_GRAPH_FILTER_GAUSS, kBlurPixel, kBlurParam);
	}
	isCaptured_ = true;
}

void Result::DrawTable() const
{
	//行ごとの出る時間・ラベル・値
	const bool isNewRecord = score_ > prevHighScore_;
	const int highScore = (std::max)(score_, prevHighScore_);
	struct Row
	{
		float startTime;
		const wchar_t* label;	//画像が無いときに出す文字
		int labelHandle;		//ラベルの画像(-1なら文字で出す)
		int value;
		bool isBig;
	};
	const Row rows[kRowNum] =
	{
		{ kKillStartTime, L"ENEMIES KILLED", labelHandles_[0], GetCountUpValue(killCount_, kKillStartTime, kKillDuration), false },
		{ kComboStartTime, L"MAX COMBO", labelHandles_[1], GetCountUpValue(maxCombo_, kComboStartTime, kComboDuration), false },
		{ kScoreStartTime, L"TOTAL SCORE", labelHandles_[2], GetCountUpValue(score_, kScoreStartTime, kScoreDuration), true },
		{ kHighScoreTime, L"HIGH SCORE", labelHandles_[3], highScore, false },
	};

	//一番上の線
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kLineAlpha);
	DrawLine(kTableLeft, kRowLines[0], kTableRight, kRowLines[0], kLineColor);

	for (int i = 0; i < kRowNum; ++i)
	{
		const Row& row = rows[i];
		if (elapsedTime_ < row.startTime) continue;

		//少し右からずれて、浮かび上がるように出る
		const float rate = std::clamp((elapsedTime_ - row.startTime) / kRowFadeTime, 0.0f, 1.0f);
		const int alpha = static_cast<int>(255 * rate);
		const int slide = static_cast<int>(kRowSlide * (1.0f - rate) * (1.0f - rate));

		//行の下の線
		const int top = kRowLines[i];
		const int bottom = kRowLines[i + 1];
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, kLineAlpha * alpha / 255);
		DrawLine(kTableLeft, bottom, kTableRight, bottom, kLineColor);

		//ラベル(左揃え)と値(右揃え)を行の高さの真ん中に置く
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		const int middle = (top + bottom) / 2;
		if (row.labelHandle != -1)
		{
			int labelW = 0;
			int labelH = 0;
			LabelImage::GetSize(row.labelHandle, &labelW, &labelH);
			DrawGraph(kLabelX + slide, middle - labelH / 2, row.labelHandle, true);
		}
		else
		{
			DrawStringToHandle(kLabelX + slide, middle - kLabelFontSize / 2, row.label, kLabelColor, labelFontHandle_.Get());
		}

		const int valueFont = row.isBig ? bigValueFontHandle_.Get() : valueFontHandle_.Get();
		const int valueSize = row.isBig ? kBigValueFontSize : kValueFontSize;
		const std::wstring value = FormatNumber(row.value);
		const int valueX = kValueRightX - GetWidth(value.c_str(), valueFont) + slide;
		DrawStringToHandle(valueX, middle - valueSize / 2, value.c_str(), kValueColor, valueFont);

		//最高記録を更新したら、最高記録の行に赤い札(ポンと出て点滅する)
		if (i == kRowNum - 1 && isNewRecord)
		{
			const float tagTime = elapsedTime_ - row.startTime - kNewRecordDelay;
			if (tagTime >= 0.0f)
			{
				const float popRate = std::clamp(tagTime / kNewRecordPopTime, 0.0f, 1.0f);
				const float tagScale = kNewRecordStartScale + (1.0f - kNewRecordStartScale) * EaseOut(popRate);
				int tagAlpha = static_cast<int>(255 * popRate);
				if (popRate >= 1.0f)
				{
					const float wave = (std::sin((tagTime - kNewRecordPopTime) * kBlinkSpeed) + 1.0f) * 0.5f;
					tagAlpha = kBlinkMinAlpha + static_cast<int>((255 - kBlinkMinAlpha) * wave);
				}

				SetDrawBlendMode(DX_BLENDMODE_ALPHA, tagAlpha * alpha / 255);
				if (newRecordHandle_ != -1)
				{
					//画像は横に長いので、表のすぐ下で数字の右端にそろえ、札の真ん中を中心に拡大する
					int tagW = 0;
					int tagH = 0;
					LabelImage::GetSize(newRecordHandle_, &tagW, &tagH);
					const float tagCenterX = static_cast<float>(kValueRightX) - tagW * 0.5f;
					const float tagCenterY = static_cast<float>(bottom + kNewRecordImageGap) + tagH * 0.5f;
					const int prevDrawMode = GetDrawMode();
					SetDrawMode(DX_DRAWMODE_BILINEAR);
					DrawRotaGraphF(tagCenterX, tagCenterY, tagScale, 0.0, newRecordHandle_, true);
					SetDrawMode(prevDrawMode);
				}
				else
				{
					//画像が無いときは、数字の左に文字の札を出す
					const int font = labelFontHandle_.Get();
					const int tagWidth = GetWidth(kNewRecordText, font);
					const float tagCenterX = static_cast<float>(valueX - kNewRecordGap) - tagWidth * 0.5f;
					const float tagCenterY = static_cast<float>(middle);
					DrawExtendStringFToHandle(tagCenterX - tagWidth * tagScale * 0.5f, tagCenterY - kLabelFontSize * tagScale * 0.5f,
						tagScale, tagScale, kNewRecordText, kRedColor, font);
				}
			}
		}
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void Result::DrawRank() const
{
	if (elapsedTime_ < kRankTime) return;

	const float time = elapsedTime_ - kRankTime;
	const float impact = elapsedTime_ - kRankImpactTime;	//叩きつけてからの時間(叩きつける前はマイナス)

	//大きい状態から加速して縮み、叩きつけたら少し縮みすぎてから戻る
	double scale = kRankImageScale;
	int alpha = 255;
	if (impact < 0.0f)
	{
		const float rate = std::clamp(time / kRankDropTime, 0.0f, 1.0f);
		scale = kRankStartScale + (kRankSquashScale - kRankStartScale) * rate * rate;
		alpha = static_cast<int>(255 * rate);
	}
	else if (impact < kRankSettleTime)
	{
		scale = kRankSquashScale + (kRankImageScale - kRankSquashScale) * EaseOut(impact / kRankSettleTime);
	}

	//表の見出しと同じ並びになるよう、画像の上にRANKの文字
	const int centerX = static_cast<int>(kRankCenterX);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	if (rankLabelHandle_ != -1)
	{
		DrawRotaGraph(centerX, kRankLabelY + kLabelFontSize / 2, 1.0, 0.0, rankLabelHandle_, true);
	}
	else
	{
		DrawStringToHandle(centerX - GetWidth(kRankLabelText, labelFontHandle_.Get()) / 2, kRankLabelY, kRankLabelText, kLabelColor, labelFontHandle_.Get());
	}

	//ランクの画像を真ん中に(出るときの拡大中にギザギザしないようバイリニアで描く)
	const int rankHandle = rankHandles_[static_cast<int>(GetRank())];
	const int prevDrawMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawRotaGraphF(kRankCenterX, kRankCenterY, scale, 0.0, rankHandle, true);
	SetDrawMode(prevDrawMode);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void Result::DrawPlayerModel() const
{
	if (resultPlayerModel_.GetHandle() == -1 || modelScreen_ == -1) return;

	//描き先を変えるとカメラはリセットされるので、ライトと霧だけ覚えておく
	const int prevScreen = GetDrawScreen();
	const VECTOR prevLightDir = GetLightDirection();
	const int prevFog = GetFogEnable();

	//専用の画面に描く
	SetDrawScreen(modelScreen_);
	ClearDrawScreen();
	SetUseZBuffer3D(true);
	SetWriteZBuffer3D(true);
	SetFogEnable(false);

	//原点に立つモデルを正面から見る
	SetupCamera_Perspective(kModelCameraFov);
	SetCameraNearFar(kModelCameraNear, kModelCameraFar);
	SetCameraPositionAndTarget_UpVecY(VGet(0.0f, kModelLookY, -kModelCameraDistance), VGet(0.0f, kModelLookY, 0.0f));
	SetLightDirection(kModelLightDir);
	resultPlayerModel_.Draw();

	//元の画面に戻す
	SetDrawScreen(prevScreen);
	SetLightDirection(prevLightDir);
	SetFogEnable(prevFog);

	//開いた直後はふわっと出す
	const float fade = std::clamp(elapsedTime_ / kModelFadeTime, 0.0f, 1.0f);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * fade));
	DrawGraph(kModelScreenX - kModelScreenWidth / 2, 0, modelScreen_, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void Result::DrawGuide() const
{
	if (!IsCountUpFinished()) return;

	const int font = guideFontHandle_.Get();

	//ボタンと説明の組を、画面の真ん中にそろえて並べる
	const int totalWidth = ButtonIcon::GetGuideWidth(kGuideItems, font, font);
	ButtonIcon::DrawGuide((Game::kScreenWidth - totalWidth) / 2, kGuideY + kGuideFontSize / 2, kGuideItems, 255,
		font, kGuideFontSize, font, kTitleColor);
}

Result::Rank Result::GetRank() const
{
	if (score_ >= rankBorder_.s) return Rank::S;
	if (score_ >= rankBorder_.a) return Rank::A;
	if (score_ >= rankBorder_.b) return Rank::B;
	return Rank::C;
}

int Result::GetCountUpValue(int target, float startTime, float duration) const
{
	float rate = std::clamp((elapsedTime_ - startTime) / duration, 0.0f, 1.0f);

	//終わりに近づくほどゆっくりにする
	rate = 1.0f - (1.0f - rate) * (1.0f - rate);

	return static_cast<int>(target * rate);
}

bool Result::IsCountUpFinished() const
{
	return elapsedTime_ >= kMenuTime;
}

void Result::PlayTimelineSe(float prevTime, bool isSkipped)
{
	SoundManager& sound = SoundManager::GetInstance();
	const float nowTime = elapsedTime_;

	//数字が増えている間は一定の間隔で鳴らす(飛ばしたときはまとめて鳴らない)
	if (!isSkipped)
	{
		struct Count
		{
			float startTime;
			float duration;
			int target;
		};
		const Count counts[] =
		{
			{ kKillStartTime, kKillDuration, killCount_ },
			{ kComboStartTime, kComboDuration, maxCombo_ },
			{ kScoreStartTime, kScoreDuration, score_ },
		};
		for (const Count& count : counts)
		{
			if (count.target <= 0) continue;
			if (nowTime < count.startTime || prevTime >= count.startTime + count.duration) continue;

			//前のフレームから鳴らす間隔を1つ以上またいだら鳴らす
			const int prevTick = static_cast<int>(std::floor((prevTime - count.startTime) / kCountSeInterval));
			const int nowTick = static_cast<int>(std::floor((std::min)(nowTime - count.startTime, count.duration) / kCountSeInterval));
			if (nowTick > prevTick)
			{
				sound.PlaySe(SoundManager::SeType::ResultCount);
				break;
			}
		}
	}

	//最高記録の札が出る瞬間
	if (score_ > prevHighScore_ && IsCrossed(prevTime, nowTime, kHighScoreTime + kNewRecordDelay))
	{
		sound.PlaySe(SoundManager::SeType::NewRecord);
	}

	//ランクを叩きつける瞬間
	if (IsCrossed(prevTime, nowTime, kRankImpactTime))
	{
		sound.PlaySe(SoundManager::SeType::ResultRank);
	}
}
