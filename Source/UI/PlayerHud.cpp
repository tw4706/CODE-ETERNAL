#include "PlayerHud.h"
#include "Player/Player.h"
#include "Weapon/Pistol.h"
#include "Enemy/EnemyBase.h"
#include "Game.h"
#include "HorrorUi.h"
#include "ButtonIcon.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>

namespace
{
	//フォントの大きさと太さ
	constexpr int kLargeFontSize = 48;
	constexpr int kSmallFontSize = 24;
	constexpr int kFontThick = 3;

	//画面端からの余白
	constexpr int kMargin = 40;

	//残弾を濃く出し続ける時間(弾数が変わってから)
	constexpr float kAmmoShowTime = 3.0f;

	//残弾の濃さ(普段と目立たせるとき)
	constexpr float kAmmoDimAlpha = 90.0f;
	constexpr float kAmmoShowAlpha = 255.0f;

	//残弾の濃さが変わる速さ(1秒あたり)
	constexpr float kAmmoFadeSpeed = 800.0f;

	//変装が使えるとき・クールタイム中の文字の濃さ
	constexpr int kDisguiseIdleAlpha = 160;

	//文字とゲージの間隔
	constexpr int kTextSpace = 4;

	//変装ゲージの大きさ
	constexpr int kDisguiseGaugeWidth = 200;
	constexpr int kDisguiseGaugeHeight = 8;

	//HPリングの画像(緑のリング)と、後ろに敷く枠の画像
	const wchar_t* const kRingPath = L"data/UI/HpRing.png";
	const wchar_t* const kRingBarPath = L"data/UI/HPRingBar.png";

	//HPリングの画面上の半径(画像はこの大きさに縮めて描く)
	constexpr int kRingRadius = 80;

	//HPの色が変わる割合
	constexpr float kCautionRate = 0.6f;
	constexpr float kDangerRate = 0.3f;

	//被弾してから白い部分が減り始めるまでの時間
	constexpr float kDelayWaitTime = 0.4f;

	//白い部分が減る速さ(1秒あたりの割合)
	constexpr float kDelaySpeed = 0.5f;

	//ピンチ時の点滅の速さと最低の明るさ
	constexpr float kBlinkSpeed = 8.0f;
	constexpr float kBlinkMinBright = 0.5f;

	//蹴りのボタンを頭からどれだけ上に出すか
	constexpr float kKickPromptHeight = 40.0f;

	//蹴りのボタン表示のフォント
	constexpr int kKickPromptFontSize = 18;
	constexpr int kKickPromptFontThick = 3;

	//ボタンの丸の半径
	constexpr float kKickButtonRadius = 15.0f;

	//ボタンの濃さ(0～255)
	constexpr int kKickButtonAlpha = 230;

	//ボタンと文字の間
	constexpr int kKickLabelSpace = 10;

	//文字の後ろの影の帯の濃さ(0～255)と、右に向かって薄くなる分割数
	constexpr int kKickShadeAlpha = 110;
	constexpr int kKickShadeDivNum = 12;

	//文字の後ろの影の帯を文字より右に伸ばす長さ
	constexpr int kKickShadeExtend = 30;

	//ボタンの下の矢印の大きさと、ボタンからの間
	constexpr float kKickArrowSize = 4.0f;
	constexpr float kKickArrowSpace = 6.0f;

	//丸を描くときの頂点数
	constexpr int kKickCircleVertexNum = 32;

	//1秒あたりの拍数(HPが減るほど速くなる。瀕死の赤い縁の脈打ちに使う)
	constexpr float kFineBeatSpeed = 1.1f;
	constexpr float kCautionBeatSpeed = 1.7f;
	constexpr float kDangerBeatSpeed = 2.6f;

	//瀕死のときの赤い縁の濃さと、鼓動のあとに引いていく速さ
	constexpr int kDangerEdgeMinAlpha = 50;
	constexpr int kDangerEdgeMaxAlpha = 170;
	constexpr float kDangerEdgeDecay = 6.0f;

	//連打の表示の中心の高さ
	constexpr int kMashCenterY = 540;

	//連打の表示のフォント
	constexpr int kMashButtonFontSize = 26;
	constexpr int kMashFontThick = 3;

	//連打のボタンの半径
	constexpr float kMashButtonRadius = 24.0f;

	//連打のボタンと文字の間
	constexpr float kMashLabelSpace = 8.0f;

	//ボタンを小刻みに押し込む速さと深さ(連打をうながす)
	constexpr float kMashTapSpeed = 28.0f;
	constexpr float kMashTapDepth = 0.1f;

	//やり切ったときにボタンを光らせる広がり
	constexpr float kMashGlowSpread = 6.0f;

	//押した瞬間の演出の長さと、広がる輪の大きさ・濃さ・太さ
	constexpr float kMashPressTime = 0.18f;
	constexpr float kMashRippleSpread = 22.0f;
	constexpr int kMashRippleAlpha = 220;
	constexpr float kMashRippleThick = 2.0f;

	//押した瞬間に横に揺らす幅と速さ
	constexpr float kMashPressShake = 3.0f;
	constexpr float kMashShakeSpeed = 90.0f;

	//やり切ったときの光る長さ
	constexpr float kMashSuccessTime = 0.35f;

	//表示が出る速さと消える速さ(1秒あたり)
	constexpr float kMashAppearSpeed = 8.0f;
	constexpr float kMashDisappearSpeed = 2.5f;

	//連打で押すボタン
	const wchar_t* const kMashButton = L"A";

	//HUDの文字の色(真っ白より少し落とす)
	const unsigned int kHudTextColor = GetColor(220, 215, 205);

	//連打の光と輪の色
	const unsigned int kMashAccentColor = GetColor(232, 230, 225);
	const unsigned int kMashAccentDangerColor = GetColor(190, 30, 30);

	//ゲージの枠の色
	const unsigned int kGaugeFrameColor = GetColor(70, 64, 56);

	//変装中の色(くすんだ黄色)
	const unsigned int kDisguiseColor = GetColor(200, 160, 50);

	//ゲージの背景の色
	const unsigned int kGaugeBackColor = GetColor(60, 60, 60);

	//変装を使い切ったときの色
	const unsigned int kDisabledColor = GetColor(128, 128, 128);

	//SetDrawBrightに渡す色
	struct BrightColor
	{
		int r;
		int g;
		int b;
	};

	constexpr BrightColor kRingDelayColor = { 255, 255, 255 };
	//HPが減ったときの色(元気なときは画像の緑のまま)
	constexpr BrightColor kCautionColor = { 200, 160, 50 };
	constexpr BrightColor kDangerColor = { 190, 30, 30 };

	/// <summary>
	/// HPの割合を取得
	/// </summary>
	/// <param name="player">プレイヤー</param>
	/// <returns>HPの割合(0から1)</returns>
	float HpRate(const Player& player)
	{
		const int maxHp = player.GetMaxHP();
		const int hp = (std::max)(player.GetHP(), 0);
		return maxHp > 0 ? static_cast<float>(hp) / maxHp : 0.0f;
	}

	/// <summary>
	/// HPの割合に合った1秒あたりの拍数
	/// </summary>
	float BeatSpeed(float rate)
	{
		if (rate > kCautionRate) return kFineBeatSpeed;
		if (rate > kDangerRate) return kCautionBeatSpeed;
		return kDangerBeatSpeed;
	}

	/// <summary>
	/// 枠つきのゲージを描画
	/// </summary>
	/// <param name="left">左端</param>
	/// <param name="top">上端</param>
	/// <param name="width">幅</param>
	/// <param name="height">高さ</param>
	/// <param name="rate">中身の割合(0から1)</param>
	/// <param name="color">中身の色</param>
	void DrawGauge(int left, int top, int width, int height, float rate, unsigned int color)
	{
		const int fillWidth = static_cast<int>(width * std::clamp(rate, 0.0f, 1.0f));

		DrawBox(left, top, left + width, top + height, kGaugeBackColor, true);
		DrawBox(left, top, left + fillWidth, top + height, color, true);
		DrawBox(left, top, left + width, top + height, kGaugeFrameColor, false);
	}

	/// <summary>
	/// 濃さを0～255に収めて半透明の描画にする
	/// </summary>
	void SetAlpha(float alpha)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, std::clamp(static_cast<int>(alpha), 0, 255));
	}

	/// <summary>
	/// 画像を読み込み、色を付けられるように白黒にする(各ピクセルのRGBの一番大きい値を明るさにする)
	/// </summary>
	/// <param name="path">画像のパス</param>
	/// <returns>白黒にした画像のハンドル(読み込めなければ-1)</returns>
	int LoadWhiteRing(const wchar_t* path)
	{
		const int soft = LoadSoftImage(path);
		if (soft == -1) return -1;

		int width = 0;
		int height = 0;
		GetSoftImageSize(soft, &width, &height);
		for (int y = 0; y < height; ++y)
		{
			for (int x = 0; x < width; ++x)
			{
				int r = 0;
				int g = 0;
				int b = 0;
				int a = 0;
				GetPixelSoftImage(soft, x, y, &r, &g, &b, &a);
				const int bright = (std::max)({ r, g, b });
				DrawPixelSoftImage(soft, x, y, bright, bright, bright, a);
			}
		}

		const int handle = CreateGraphFromSoftImage(soft);
		DeleteSoftImage(soft);
		return handle;
	}

	/// <summary>
	/// 明るさを掛けて描画色を設定
	/// </summary>
	/// <param name="color">色</param>
	/// <param name="bright">明るさ(0から1)</param>
	void SetBright(const BrightColor& color, float bright = 1.0f)
	{
		SetDrawBright(static_cast<int>(color.r * bright), static_cast<int>(color.g * bright), static_cast<int>(color.b * bright));
	}
}

PlayerHud::PlayerHud()
{
}

PlayerHud::~PlayerHud()
{
	if (ringHandle_ != -1)
	{
		DeleteGraph(ringHandle_);
	}
	if (ringWhiteHandle_ != -1)
	{
		DeleteGraph(ringWhiteHandle_);
	}
	if (ringBarHandle_ != -1)
	{
		DeleteGraph(ringBarHandle_);
	}
}

void PlayerHud::Init()
{
	//フォントと画像は最初の1回だけ作る
	largeFontHandle_.Create(kLargeFontSize, kFontThick, GameFont::kLatin);
	smallFontHandle_.Create(kSmallFontSize, kFontThick);
	kickPromptFontHandle_.Create(kKickPromptFontSize, kKickPromptFontThick);
	mashButtonFontHandle_.Create(kMashButtonFontSize, kMashFontThick, GameFont::kLatin);
	if (ringHandle_ == -1)
	{
		ringHandle_ = LoadGraph(kRingPath);
		ringWhiteHandle_ = LoadWhiteRing(kRingPath);
		ringBarHandle_ = LoadGraph(kRingBarPath);
	}

	delayRate_ = 1.0f;
	prevRate_ = 1.0f;
	delayWaitTimer_ = 0.0f;
	blinkTimer_ = 0.0f;
	beatPhase_ = 0.0f;

	ammoShowTimer_ = 0.0f;
	ammoAlpha_ = kAmmoDimAlpha;
	prevAmmo_ = -1;
	prevReserve_ = -1;

	mashPrompt_ = MashPrompt();
	mashAppear_ = 0.0f;
	mashTimer_ = 0.0f;
	mashPressTimer_ = 0.0f;
	mashSuccessTimer_ = 0.0f;
}

void PlayerHud::Update(const Player& player, float deltaTime)
{
	const float rate = HpRate(player);

	//被弾したら少し待つ
	if (rate < prevRate_)
	{
		delayWaitTimer_ = kDelayWaitTime;
	}
	prevRate_ = rate;

	//回復したら合わせる
	if (rate >= delayRate_)
	{
		delayRate_ = rate;
	}
	else if (delayWaitTimer_ > 0.0f)
	{
		delayWaitTimer_ -= deltaTime;
	}
	else
	{
		delayRate_ = (std::max)(delayRate_ - kDelaySpeed * deltaTime, rate);
	}

	blinkTimer_ += deltaTime;

	//HPが減るほど鼓動を速くする
	beatPhase_ = std::fmod(beatPhase_ + BeatSpeed(rate) * deltaTime, 1.0f);

	UpdateAmmoAlpha(player, deltaTime);

	UpdateMashPrompt(player.GetMashPrompt(), deltaTime);
}

void PlayerHud::UpdateAmmoAlpha(const Player& player, float deltaTime)
{
	const Pistol* pPistol = player.GetPistol();
	if (!pPistol) return;

	//撃ったりリロードしたりして弾数が変わったら、しばらく濃く出す
	const int ammo = pPistol->GetAmmo();
	const int reserve = pPistol->GetReserveAmmo();
	if (prevAmmo_ >= 0 && (ammo != prevAmmo_ || reserve != prevReserve_))
	{
		ammoShowTimer_ = kAmmoShowTime;
	}
	prevAmmo_ = ammo;
	prevReserve_ = reserve;
	ammoShowTimer_ = (std::max)(ammoShowTimer_ - deltaTime, 0.0f);

	//構え中・弾数が変わった直後・マガジンが空のときは濃く
	const bool isShow = player.IsAiming() || ammoShowTimer_ > 0.0f || ammo <= 0;
	const float target = isShow ? kAmmoShowAlpha : kAmmoDimAlpha;
	const float step = kAmmoFadeSpeed * deltaTime;
	ammoAlpha_ = target > ammoAlpha_ ? (std::min)(ammoAlpha_ + step, target) : (std::max)(ammoAlpha_ - step, target);
}

void PlayerHud::UpdateMashPrompt(const MashPrompt& prompt, float deltaTime)
{
	//消え切ってから出るときは押し込む動きを最初から
	if (prompt.isActive && mashAppear_ <= 0.0f)
	{
		mashTimer_ = 0.0f;
	}

	//受け付け中かやり切った直後なら情報を受け取る
	if (prompt.isActive || prompt.isSucceeded)
	{
		if (prompt.pressCount > mashPrompt_.pressCount)
		{
			mashPressTimer_ = kMashPressTime;
		}
		if (prompt.isSucceeded && !mashPrompt_.isSucceeded)
		{
			mashSuccessTimer_ = kMashSuccessTime;
		}
		mashPrompt_ = prompt;
	}

	//受け付け中だけ出し、終わったらゆっくり消す
	if (prompt.isActive)
	{
		mashAppear_ = (std::min)(mashAppear_ + kMashAppearSpeed * deltaTime, 1.0f);
	}
	else
	{
		mashAppear_ = (std::max)(mashAppear_ - kMashDisappearSpeed * deltaTime, 0.0f);
	}

	mashTimer_ += deltaTime;
	mashPressTimer_ = (std::max)(mashPressTimer_ - deltaTime, 0.0f);
	mashSuccessTimer_ = (std::max)(mashSuccessTimer_ - deltaTime, 0.0f);
}

void PlayerHud::Draw(const Player& player) const
{
	DrawDangerEdge(player);
	DrawHpRing(player);
	DrawAmmo(player);
	DrawDisguise(player, Game::kScreenHeight - kMargin);
	DrawKickDisplay(player);
	DrawMashPrompt();
}

void PlayerHud::DrawHpRing(const Player& player) const
{
	const float rate = HpRate(player);
	const int centerX = Game::kScreenWidth - kMargin - kRingRadius;
	const int centerY = Game::kScreenHeight - kMargin - kRingRadius;

	//画像を半径に合わせて縮める
	int graphWidth = 0;
	int graphHeight = 0;
	GetGraphSize(ringHandle_, &graphWidth, &graphHeight);
	const double scale = (graphWidth > 0) ? kRingRadius * 2.0 / graphWidth : 1.0;

	//縮めて描くので、なめらかに補間する(しないとガタガタになる)
	const int prevDrawMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_BILINEAR);

	//後ろの枠
	DrawRotaGraph(centerX, centerY, scale, 0.0, ringBarHandle_, true);

	//遅れて減る部分(白くしたリング)
	SetBright(kRingDelayColor);
	DrawCircleGauge(centerX, centerY, delayRate_ * 100.0, ringWhiteHandle_, 0.0, scale);

	//今のHP。元気なときは緑の画像のまま、減ったら白くしたリングに色を付ける(瀕死のときは点滅させる)
	if (rate > kCautionRate)
	{
		SetDrawBright(255, 255, 255);
		DrawCircleGauge(centerX, centerY, rate * 100.0, ringHandle_, 0.0, scale);
	}
	else
	{
		if (rate > kDangerRate)
		{
			SetBright(kCautionColor);
		}
		else
		{
			const float wave = (std::sin(blinkTimer_ * kBlinkSpeed) + 1.0f) * Game::kHalf;
			SetBright(kDangerColor, kBlinkMinBright + (1.0f - kBlinkMinBright) * wave);
		}
		DrawCircleGauge(centerX, centerY, rate * 100.0, ringWhiteHandle_, 0.0, scale);
	}

	SetDrawBright(255, 255, 255);
	SetDrawMode(prevDrawMode);
}

void PlayerHud::DrawDangerEdge(const Player& player) const
{
	const float rate = HpRate(player);
	if (rate <= 0.0f || rate > kDangerRate) return;

	//拍の頭で濃くなり、次の拍までに引いていく
	const float pulse = std::exp(-beatPhase_ * kDangerEdgeDecay);

	const int alpha = kDangerEdgeMinAlpha + static_cast<int>((kDangerEdgeMaxAlpha - kDangerEdgeMinAlpha) * pulse);
	HorrorUi::DrawRedEdge(Game::kScreenWidth, Game::kScreenHeight, alpha);
}

void PlayerHud::DrawDisguise(const Player& player, int bottomY) const
{
	const Disguise& disguise = player.GetDisguise();

	//変装中は残り時間をゲージで出す
	if (disguise.IsDisguising())
	{
		const float maxTime = disguise.GetDisguiseTime();
		const float rate = maxTime > 0.0f ? disguise.GetDisguiseTimer() / maxTime : 0.0f;

		const int gaugeTop = bottomY - kDisguiseGaugeHeight;
		DrawGauge(kMargin, gaugeTop, kDisguiseGaugeWidth, kDisguiseGaugeHeight, rate, kDisguiseColor);

		const int textY = gaugeTop - kTextSpace - kSmallFontSize;
		DrawFormatStringToHandle(kMargin, textY, kDisguiseColor, smallFontHandle_.Get(), L"変装中 %.1f秒", disguise.GetDisguiseTimer());
		return;
	}

	const int gaugeTop = bottomY - kDisguiseGaugeHeight;
	const int textY = gaugeTop - kTextSpace - kSmallFontSize;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kDisguiseIdleAlpha);

	//クールタイム中は、また使えるようになるまでをゲージがたまっていく形で出す
	if (disguise.IsCoolingDown())
	{
		const float cooldownTime = disguise.GetCooldownTime();
		const float rate = cooldownTime > 0.0f ? 1.0f - disguise.GetCooldownTimer() / cooldownTime : 1.0f;
		DrawGauge(kMargin, gaugeTop, kDisguiseGaugeWidth, kDisguiseGaugeHeight, rate, kDisabledColor);
		DrawFormatStringToHandle(kMargin, textY, kDisabledColor, smallFontHandle_.Get(), L"変装 準備中 %d秒", static_cast<int>(std::ceil(disguise.GetCooldownTimer())));
	}
	//使えるときはゲージを満タンにして知らせる
	else
	{
		DrawGauge(kMargin, gaugeTop, kDisguiseGaugeWidth, kDisguiseGaugeHeight, 1.0f, kDisguiseColor);
		DrawStringToHandle(kMargin, textY, L"変装 使用可能", kHudTextColor, smallFontHandle_.Get());
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void PlayerHud::DrawAmmo(const Player& player) const
{
	const Pistol* pPistol = player.GetPistol();
	if (!pPistol) return;

	const int ammo = pPistol->GetAmmo();
	const int reserve = pPistol->GetReserveAmmo();
	const int centerX = Game::kScreenWidth - kMargin - kRingRadius;
	const int centerY = Game::kScreenHeight - kMargin - kRingRadius;

	//マガジンの弾数と予備弾数を縦に並べてリングの中央に置く
	const int ammoTop = centerY - (kLargeFontSize + kSmallFontSize) / 2;
	const int reserveTop = ammoTop + kLargeFontSize;

	SetAlpha(ammoAlpha_);

	//マガジンの弾数(空なら赤)
	const unsigned int color = ammo > 0 ? kHudTextColor : GetColor(kDangerColor.r, kDangerColor.g, kDangerColor.b);
	const int ammoWidth = GetDrawFormatStringWidthToHandle(largeFontHandle_.Get(), L"%d", ammo);
	DrawFormatStringToHandle(centerX - ammoWidth / 2, ammoTop, color, largeFontHandle_.Get(), L"%d", ammo);

	//予備弾数
	const int reserveWidth = GetDrawFormatStringWidthToHandle(smallFontHandle_.Get(), L"/ %d", reserve);
	DrawFormatStringToHandle(centerX - reserveWidth / 2, reserveTop, kHudTextColor, smallFontHandle_.Get(), L"/ %d", reserve);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void PlayerHud::DrawKickDisplay(const Player& player) const
{
	//フィニッシュを優先する
	const bool isFinish = player.CanFinish();
	if (!isFinish && !player.CanKick()) return;

	auto pTarget = isFinish ? player.GetFinishTarget() : player.GetKickTarget();
	if (!pTarget) return;

	//頭の少し上の位置を画面の座標に変換する
	Vector3 promptPos = pTarget->GetHeadPos();
	promptPos.y += kKickPromptHeight;
	VECTOR screenPos = ConvWorldPosToScreenPos(promptPos.ToDxlibVector());

	//zが0から1の範囲外ならカメラの後ろか描画範囲の外なので表示しない
	if (screenPos.z <= 0.0f || screenPos.z >= 1.0f) return;

	const wchar_t* const button = L"A";
	const wchar_t* const label = isFinish ? L"フィニッシュ" : L"蹴り";
	const int font = kickPromptFontHandle_.Get();
	const int fontSize = GetFontSizeToHandle(font);

	//ボタンの丸が敵の頭の真上に来るようにし、文字はその右に並べる
	const float buttonX = screenPos.x;
	const float buttonY = screenPos.y;
	const int centerY = static_cast<int>(buttonY);
	const int labelX = static_cast<int>(buttonX + kKickButtonRadius) + kKickLabelSpace;
	const int labelWidth = GetDrawStringWidthToHandle(label, static_cast<int>(wcslen(label)), font);

	//矢印の色
	const unsigned int arrowColor = GetColor(240, 240, 240);

	//文字の後ろに、右に向かって薄くなる影の帯を描く
	const int shadeLeft = static_cast<int>(buttonX);
	const int shadeRight = labelX + labelWidth + kKickShadeExtend;
	const int shadeHalfHeight = static_cast<int>(kKickButtonRadius * 0.8f);
	const int shadeStep = (shadeRight - shadeLeft) / kKickShadeDivNum + 1;
	for (int i = 0; i < kKickShadeDivNum; i++)
	{
		const int x = shadeLeft + shadeStep * i;
		const float rate = 1.0f - static_cast<float>(i) / kKickShadeDivNum;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kKickShadeAlpha * rate));
		DrawBox(x, centerY - shadeHalfHeight, x + shadeStep, centerY + shadeHalfHeight, Game::BlackColor(), true);
	}

	//ボタン
	const int buttonSize = static_cast<int>(kKickButtonRadius * 2.0f);
	const ButtonIcon::Style style = isFinish ? ButtonIcon::Style::Solid : ButtonIcon::Style::Outline;
	ButtonIcon::Draw(static_cast<int>(buttonX - kKickButtonRadius), centerY, button, kKickButtonAlpha, font, fontSize, style, buttonSize);

	//ボタンの下に敵を指す小さな矢印
	const float arrowTop = buttonY + kKickButtonRadius + kKickArrowSpace;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kKickButtonAlpha);
	DrawLineAA(buttonX - kKickArrowSize, arrowTop, buttonX, arrowTop + kKickArrowSize, arrowColor, 1.5f);
	DrawLineAA(buttonX + kKickArrowSize, arrowTop, buttonX, arrowTop + kKickArrowSize, arrowColor, 1.5f);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//行動の名前
	DrawStringToHandle(labelX, centerY - fontSize / 2, label, Game::WhiteColor(), font, Game::BlackColor());
}

void PlayerHud::DrawMashPrompt() const
{
	if (mashAppear_ <= 0.0f) return;

	const float appear = mashAppear_;
	const float pressRate = mashPressTimer_ / kMashPressTime;
	const float successRate = mashSuccessTimer_ / kMashSuccessTime;
	const unsigned int accentColor = mashPrompt_.isDanger ? kMashAccentDangerColor : kMashAccentColor;

	//押した瞬間に少し横に揺らす
	const int shakeX = static_cast<int>(std::sin(mashTimer_ * kMashShakeSpeed) * kMashPressShake * pressRate);
	const float buttonX = static_cast<float>(Game::kScreenWidth / 2 + shakeX);
	const float buttonY = static_cast<float>(kMashCenterY);

	//連打をうながすように、ボタンを小刻みに押し込む
	const float tap = (std::sin(mashTimer_ * kMashTapSpeed) + 1.0f) * Game::kHalf;
	const float radius = kMashButtonRadius * (1.0f - kMashTapDepth * tap);

	//押した瞬間に輪が広がる
	if (pressRate > 0.0f)
	{
		SetAlpha(kMashRippleAlpha * pressRate * appear);
		DrawCircleAA(buttonX, buttonY, kMashButtonRadius + kMashRippleSpread * (1.0f - pressRate),
			kKickCircleVertexNum, accentColor, false, kMashRippleThick);
	}

	//ボタン(今押してほしいので白く塗る)
	const int buttonFont = mashButtonFontHandle_.Get();
	ButtonIcon::Draw(static_cast<int>(buttonX - radius), kMashCenterY, kMashButton, static_cast<int>(255.0f * appear),
		buttonFont, GetFontSizeToHandle(buttonFont), ButtonIcon::Style::Solid, static_cast<int>(radius * 2.0f));

	//ボタンの下に何をするか
	if (mashPrompt_.label[0] != L'\0')
	{
		const int labelFont = kickPromptFontHandle_.Get();
		const int labelWidth = GetDrawStringWidthToHandle(mashPrompt_.label, static_cast<int>(wcslen(mashPrompt_.label)), labelFont);
		SetAlpha(255.0f * appear);
		DrawStringToHandle(Game::kScreenWidth / 2 - labelWidth / 2, static_cast<int>(kMashCenterY + kMashButtonRadius + kMashLabelSpace),
			mashPrompt_.label, Game::WhiteColor(), labelFont, Game::BlackColor());
	}

	//やり切ったらボタンを白く光らせる
	if (successRate > 0.0f)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(255 * successRate));
		DrawCircleAA(buttonX, buttonY, kMashButtonRadius + kMashGlowSpread, kKickCircleVertexNum, Game::WhiteColor(), true);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
