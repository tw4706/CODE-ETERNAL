#include "Result.h"
#include "Game.h"
#include "Input.h"
#include "SoundManager.h"
#include "ButtonIcon.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <string>

namespace
{
	//左に出すキャラクターの画像(無ければ出さない)
	const wchar_t* const kCharacterPath = L"data/UI/ResultCharacter.png";

	//ランクの画像(S,A,B,Cの順)
	const wchar_t* const kRankImagePaths[] =
	{
		L"data/UI/scoreAttack_s.png",
		L"data/UI/scoreAttack_a.png",
		L"data/UI/scoreAttack_b.png",
		L"data/UI/scoreAttack_c.png",
	};

	//文字
	const wchar_t* const kTitleText = L"RESULT";
	const wchar_t* const kTimeUpText = L"TIME UP";
	const wchar_t* const kGameOverText = L"GAME OVER";
	const wchar_t* const kRankLabelText = L"RANK";
	const wchar_t* const kNewRecordText = L"NEW RECORD";
	const std::vector<ButtonIcon::GuideItem> kGuideItems = { { L"B", L"ステージ選択" }, { L"A", L"リスタート" } };

	//フォントの大きさと太さ
	constexpr int kTitleFontSize = 46;
	constexpr int kTitleFontThick = 6;
	constexpr int kLabelFontSize = 18;
	constexpr int kValueFontSize = 28;
	constexpr int kBigValueFontSize = 38;
	constexpr int kGuideFontSize = 20;
	constexpr int kFontThick = 3;

	//背景(ぼかしの強さと暗さ)
	constexpr int kBlurPixel = 32;
	constexpr int kBlurParam = 1400;
	constexpr int kBackDarkAlpha = 130;

	//キャラクターの画像(左下に寄せ、画面の高さに合わせる)
	constexpr int kCharacterLeft = 0;

	//見出し
	constexpr int kTableLeft = 406;
	constexpr int kTableRight = 872;
	constexpr int kTitleY = 180;
	constexpr int kSubTitleY = 152;

	//表(行の区切り線のY。5本の線の間が4行になる)
	constexpr int kRowLines[] = { 265, 327, 387, 457, 519 };
	constexpr int kRowNum = 4;
	constexpr int kLabelX = 440;
	constexpr int kValueRightX = 840;
	constexpr int kLineAlpha = 140;
	constexpr int kRowSlide = 30;			//行が出るときに右からずれてくる量
	constexpr float kRowFadeTime = 0.25f;	//行が出きるまでの時間

	//NEW RECORDの札(大きい状態からポンと縮んで出て、そのあと点滅する)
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
	constexpr double kRankImageScale = 1.0;	//ランク画像(512x512)の拡大率(縮めずにそのままの大きさ)

	//ランクの叩きつけ(大きい状態から加速して縮み、少し縮みすぎてから戻る)
	constexpr float kRankDropTime = 0.16f;		//叩きつけるまでの時間
	constexpr float kRankSettleTime = 0.2f;		//縮みすぎから戻るまでの時間
	constexpr double kRankStartScale = 2.4;		//出始めの拡大率
	constexpr double kRankSquashScale = 0.9;	//叩きつけた瞬間の拡大率

	//叩きつけた瞬間の揺れ・画面の白い光・広がる衝撃の輪
	constexpr float kShakeTime = 0.3f;
	constexpr float kShakePower = 12.0f;
	constexpr float kFlashTime = 0.3f;
	constexpr int kFlashAlpha = 170;
	constexpr float kShockTime = 0.45f;
	constexpr float kShockStartRadius = 110.0f;
	constexpr float kShockEndRadius = 330.0f;
	constexpr float kShockThick = 10.0f;
	constexpr int kShockAlpha = 200;

	//Sランクだけ後ろで回る光の筋
	constexpr int kRayNum = 12;
	constexpr float kRayHalfAngle = 0.09f;		//1本の筋の太さの半分(ラジアン)
	constexpr float kRayLength = 340.0f;
	constexpr float kRaySpeed = 0.4f;			//回る速さ(ラジアン/秒)
	constexpr float kRayFadeTime = 0.3f;
	constexpr int kRayAlpha = 90;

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
	const unsigned int kWhiteColor = GetColor(255, 255, 255);
	const unsigned int kGoldColor = GetColor(255, 210, 80);

	/// <summary>
	/// 終わりに近づくほどゆっくりになる補間(0から1)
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
	if (characterHandle_ != -1) DeleteGraph(characterHandle_);
	for (int& handle : rankHandles_)
	{
		if (handle != -1) DeleteGraph(handle);
	}
}

void Result::Init(const RankBorder& rankBorder)
{
	rankBorder_ = rankBorder;
	isOpen_ = false;

	//フォントと画像は最初の1回だけ作る
	titleFontHandle_.Create(kTitleFontSize, kTitleFontThick, GameFont::kLatin);
	labelFontHandle_.Create(kLabelFontSize, kFontThick, GameFont::kLatin);
	valueFontHandle_.Create(kValueFontSize, kFontThick, GameFont::kLatin);
	bigValueFontHandle_.Create(kBigValueFontSize, kFontThick, GameFont::kLatin);
	guideFontHandle_.Create(kGuideFontSize, kFontThick);
	if (characterHandle_ == -1)
	{
		characterHandle_ = LoadGraph(kCharacterPath);
	}
	for (int i = 0; i < static_cast<int>(Rank::Num); ++i)
	{
		if (rankHandles_[i] == -1)
		{
			rankHandles_[i] = LoadGraph(kRankImagePaths[i]);
		}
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
}

Result::Choice Result::Update(float deltaTime)
{
	if (!isOpen_) return Choice::None;

	const Input& input = Input::GetInstance();

	//光の筋や衝撃の輪を動かし続けるため、時間は数え終わったあとも進める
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

void Result::Draw() const
{
	if (!isOpen_) return;

	//開いた直後の画面をぼかして背景にする
	CaptureBackground();
	if (backHandle_ != -1)
	{
		DrawGraph(0, 0, backHandle_, FALSE);
	}
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kBackDarkAlpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//左のキャラクター(画像があるときだけ。下端を画面の下にそろえる)
	if (characterHandle_ != -1)
	{
		int width = 0;
		int height = 0;
		GetGraphSize(characterHandle_, &width, &height);
		DrawGraph(kCharacterLeft, Game::kScreenHeight - height, characterHandle_, TRUE);
	}

	//見出し。上に小さく、どう終わったか
	const int centerX = (kTableLeft + kTableRight) / 2;
	const wchar_t* subTitle = isTimeUp_ ? kTimeUpText : kGameOverText;
	DrawStringToHandle(centerX - GetWidth(subTitle, labelFontHandle_.Get()) / 2, kSubTitleY, subTitle, kRedColor, labelFontHandle_.Get());
	DrawStringToHandle(centerX - GetWidth(kTitleText, titleFontHandle_.Get()) / 2, kTitleY, kTitleText, kTitleColor, titleFontHandle_.Get());

	DrawTable();
	DrawRank();
	DrawGuide();
}

void Result::CaptureBackground() const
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
		const wchar_t* label;
		int value;
		bool isBig;
	};
	const Row rows[kRowNum] =
	{
		{ kKillStartTime, L"ENEMIES KILLED", GetCountUpValue(killCount_, kKillStartTime, kKillDuration), false },
		{ kComboStartTime, L"MAX COMBO", GetCountUpValue(maxCombo_, kComboStartTime, kComboDuration), false },
		{ kScoreStartTime, L"TOTAL SCORE", GetCountUpValue(score_, kScoreStartTime, kScoreDuration), true },
		{ kHighScoreTime, L"HIGH SCORE", highScore, false },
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
		DrawStringToHandle(kLabelX + slide, middle - kLabelFontSize / 2, row.label, kLabelColor, labelFontHandle_.Get());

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
				const int font = labelFontHandle_.Get();
				const int tagWidth = GetWidth(kNewRecordText, font);
				const float popRate = std::clamp(tagTime / kNewRecordPopTime, 0.0f, 1.0f);
				const float tagScale = kNewRecordStartScale + (1.0f - kNewRecordStartScale) * EaseOut(popRate);
				int tagAlpha = static_cast<int>(255 * popRate);
				if (popRate >= 1.0f)
				{
					const float wave = (std::sin((tagTime - kNewRecordPopTime) * kBlinkSpeed) + 1.0f) * 0.5f;
					tagAlpha = kBlinkMinAlpha + static_cast<int>((255 - kBlinkMinAlpha) * wave);
				}

				//札の真ん中を中心に拡大する
				const float tagCenterX = static_cast<float>(valueX - kNewRecordGap) - tagWidth * 0.5f;
				const float tagCenterY = static_cast<float>(middle);
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, tagAlpha * alpha / 255);
				DrawExtendStringFToHandle(tagCenterX - tagWidth * tagScale * 0.5f, tagCenterY - kLabelFontSize * tagScale * 0.5f,
					tagScale, tagScale, kNewRecordText, kRedColor, font);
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
	const bool isRankS = (GetRank() == Rank::S);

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

	//叩きつけた直後はだんだん弱くなるように揺らす
	float shakeX = 0.0f;
	float shakeY = 0.0f;
	if (impact >= 0.0f && impact < kShakeTime)
	{
		const float rest = 1.0f - impact / kShakeTime;
		const float power = kShakePower * rest * rest;
		shakeX = std::sin(impact * 90.0f) * power;
		shakeY = std::cos(impact * 73.0f) * power;
	}

	//表の見出しと同じ並びになるよう、画像の上にRANKの文字
	const int centerX = static_cast<int>(kRankCenterX);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawStringToHandle(centerX - GetWidth(kRankLabelText, labelFontHandle_.Get()) / 2, kRankLabelY, kRankLabelText, kLabelColor, labelFontHandle_.Get());

	//Sランクは後ろで光の筋が回る
	if (isRankS && impact >= 0.0f)
	{
		DrawRankRays(impact);
	}

	//叩きつけた瞬間に広がる輪
	if (impact >= 0.0f && impact < kShockTime)
	{
		const float rate = impact / kShockTime;
		const float radius = kShockStartRadius + (kShockEndRadius - kShockStartRadius) * EaseOut(rate);
		const float thick = kShockThick * (1.0f - rate) + 1.0f;
		SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(kShockAlpha * (1.0f - rate)));
		DrawCircleAA(kRankCenterX, kRankCenterY, radius, 64, isRankS ? kGoldColor : kWhiteColor, FALSE, thick);
	}

	//ランクの画像を真ん中に(出るときの拡大中にギザギザしないようバイリニアで描く)
	const int rankHandle = rankHandles_[static_cast<int>(GetRank())];
	const int prevDrawMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawRotaGraphF(kRankCenterX + shakeX, kRankCenterY + shakeY, scale, 0.0, rankHandle, TRUE);
	SetDrawMode(prevDrawMode);

	//叩きつけた瞬間に画面全体を白く光らせる
	if (impact >= 0.0f && impact < kFlashTime)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kFlashAlpha * (1.0f - impact / kFlashTime)));
		DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, kWhiteColor, TRUE);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void Result::DrawRankRays(float impactTime) const
{
	//加算で重ねて光らせる。叩きつけたあとに浮かび上がり、ゆっくり回り続ける
	const float fade = std::clamp(impactTime / kRayFadeTime, 0.0f, 1.0f);
	const float baseAngle = impactTime * kRaySpeed;
	SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(kRayAlpha * fade));
	for (int i = 0; i < kRayNum; ++i)
	{
		//中心から外に向かって広がる細い三角形を1本の筋にする
		const float angle = baseAngle + DX_TWO_PI_F * i / kRayNum;
		const float x1 = kRankCenterX + std::cos(angle - kRayHalfAngle) * kRayLength;
		const float y1 = kRankCenterY + std::sin(angle - kRayHalfAngle) * kRayLength;
		const float x2 = kRankCenterX + std::cos(angle + kRayHalfAngle) * kRayLength;
		const float y2 = kRankCenterY + std::sin(angle + kRayHalfAngle) * kRayLength;
		DrawTriangleAA(kRankCenterX, kRankCenterY, x1, y1, x2, y2, kGoldColor, TRUE);
	}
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
