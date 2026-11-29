#pragma once
#include "FontHandle.h"
#include "Scene.h"
#include "Fade.h"
#include "CursorBar.h"
#include "Stage/StageData.h"

/// <summary>
/// ポーズ画面
/// ゲームシーンの上に積み、再開・設定・リトライ・ステージ選択を選ぶ
/// 設定ではカメラ感度を変えられる
/// </summary>
class PauseScene :public Scene
{
public:
	/// <param name="stage">遊んでいるステージ(リトライで使う)</param>
	/// <param name="carryAmmo">ステージに入ったときに持ち越していた弾の合計(リトライで使う。-1なら持ち越さない)</param>
	PauseScene(SceneManager& sceneManager, const StageInfo& stage, int carryAmmo = -1);
	~PauseScene();

	void Init()override;
	void Update()override;
	void Draw()override;

private:
	/// <summary>
	/// 開いている画面
	/// </summary>
	enum class Page
	{
		Main,		//ポーズ画面
		Setting,	//設定画面
	};

	/// <summary>
	/// ポーズ画面の更新
	/// </summary>
	void UpdateMain();

	/// <summary>
	/// 設定画面の更新
	/// </summary>
	void UpdateSetting();

	/// <summary>
	/// 設定画面からポーズ画面に戻る
	/// </summary>
	void BackToMain();

	/// <summary>
	/// 項目の名前とカーソルを描く
	/// </summary>
	/// <param name="names">項目の名前</param>
	/// <param name="menuNum">項目の数</param>
	/// <param name="x">項目の左端</param>
	void DrawMenu(const wchar_t* const names[], int menuNum, int x) const;

	/// <summary>
	/// 設定画面の値を描く
	/// </summary>
	void DrawSetting() const;

	/// <summary>
	/// 選んでいる設定の段階を増減する
	/// </summary>
	/// <param name="add">増やす段階(減らすときは負)</param>
	void ChangeSetting(int add);

	/// <summary>
	/// 設定のスライダーを描く
	/// </summary>
	/// <param name="y">項目の高さ</param>
	/// <param name="value">今の段階</param>
	/// <param name="minValue">段階の下限</param>
	/// <param name="maxValue">段階の上限</param>
	/// <param name="color">描く色</param>
	void DrawSlider(int y, int value, int minValue, int maxValue, unsigned int color) const;

	/// <summary>
	/// 設定を変えていたらセーブする
	/// </summary>
	void SaveIfChanged();

	/// <summary>
	/// カーソルを選んでいる項目へ寄せる
	/// </summary>
	void UpdateCursor();

	//遊んでいるステージ
	StageInfo stage_;

	//ステージに入ったときに持ち越していた弾の合計(リトライで使う)
	int carryAmmo_ = -1;

	//開いている画面
	Page page_ = Page::Main;

	//選んでいる項目の番号
	int cursor_ = 0;

	//設定を変えたかどうか
	bool isSettingChanged_ = false;

	//フェード
	Fade fade_;

	//フェードアウトの後に進むシーン
	std::shared_ptr<Scene> nextScene_;

	//表示のフォント
	FontHandle titleFontHandle_;
	FontHandle textFontHandle_;

	//選んでいる項目のカーソル
	CursorBar cursorBar_;
};
