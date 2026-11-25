#pragma once
#include "FontHandle.h"
#include "Player/MashPrompt.h"

class Player;

/// <summary>
/// プレイヤーのHUD(HP・残弾数・変装・蹴りのボタン)
/// </summary>
class PlayerHud
{
public:
	PlayerHud();
	~PlayerHud();

	//コピーを禁止
	PlayerHud(const PlayerHud&) = delete;
	PlayerHud& operator=(const PlayerHud&) = delete;

	/// <summary>
	/// 初期化
	/// </summary>
	void Init();

	/// <summary>
	/// 更新
	/// </summary>
	/// <param name="player">表示するプレイヤー</param>
	/// <param name="deltaTime">経過時間</param>
	void Update(const Player& player, float deltaTime);

	/// <summary>
	/// 描画
	/// </summary>
	/// <param name="player">表示するプレイヤー</param>
	void Draw(const Player& player) const;

private:
	/// <summary>
	/// HPリングの描画
	/// </summary>
	/// <param name="player">表示するプレイヤー</param>
	void DrawHpRing(const Player& player) const;

	/// <summary>
	/// 瀕死のとき、鼓動に合わせて画面の縁を赤くにじませる
	/// </summary>
	/// <param name="player">表示するプレイヤー</param>
	void DrawDangerEdge(const Player& player) const;

	/// <summary>
	/// 変装の残り時間と残り回数の描画
	/// </summary>
	/// <param name="player">表示するプレイヤー</param>
	/// <param name="bottomY">表示の下端のY座標</param>
	void DrawDisguise(const Player& player, int bottomY) const;

	/// <summary>
	/// 残弾数の描画
	/// </summary>
	/// <param name="player">表示するプレイヤー</param>
	void DrawAmmo(const Player& player) const;

	/// <summary>
	/// 残弾の濃さの更新
	/// </summary>
	/// <param name="player">表示するプレイヤー</param>
	/// <param name="deltaTime">経過時間</param>
	void UpdateAmmoAlpha(const Player& player, float deltaTime);

	/// <summary>
	/// 蹴りかフィニッシュを出せるときに、敵の頭上にボタンを表示する
	/// </summary>
	/// <param name="player">表示するプレイヤー</param>
	void DrawKickDisplay(const Player& player) const;

	/// <summary>
	/// 連打の表示の更新(出し入れと押した瞬間の演出)
	/// </summary>
	/// <param name="prompt">プレイヤーから受け取った連打の情報</param>
	/// <param name="deltaTime">経過時間</param>
	void UpdateMashPrompt(const MashPrompt& prompt, float deltaTime);

	/// <summary>
	/// 噛みつきやダウン中の敵への連打をうながす表示
	/// </summary>
	void DrawMashPrompt() const;
private:

	//フォントハンドル
	FontHandle largeFontHandle_;
	FontHandle smallFontHandle_;

	//蹴りのボタン表示のフォント
	FontHandle kickPromptFontHandle_;

	//連打のボタンの文字のフォント
	FontHandle mashButtonFontHandle_;

	//最後に受け取った連打の情報(消えていく間も使う)
	MashPrompt mashPrompt_;

	//連打の表示の出具合(0から1)
	float mashAppear_ = 0.0f;

	//連打の表示が出てからの時間(ボタンを押し込む動きに使う)
	float mashTimer_ = 0.0f;

	//押した瞬間の演出の残り時間
	float mashPressTimer_ = 0.0f;

	//やり切ったときの演出の残り時間
	float mashSuccessTimer_ = 0.0f;

	//HPリングの画像(緑のまま)と、色を付けるために白くした画像、後ろの枠の画像
	int ringHandle_ = -1;
	int ringWhiteHandle_ = -1;
	int ringBarHandle_ = -1;

	//遅れて減るHPの割合
	float delayRate_ = 1.0f;

	//前のフレームのHPの割合
	float prevRate_ = 1.0f;

	//遅れて減り始めるまでの時間
	float delayWaitTimer_ = 0.0f;

	//ピンチ時の点滅用
	float blinkTimer_ = 0.0f;

	//鼓動の進み具合(拍の数。1で1拍)
	float beatPhase_ = 0.0f;

	//残弾を濃く出す残り時間
	float ammoShowTimer_ = 0.0f;

	//残弾の今の濃さ(0から255)
	float ammoAlpha_ = 0.0f;

	//前のフレームの弾数と予備弾数
	int prevAmmo_ = -1;
	int prevReserve_ = -1;
};
