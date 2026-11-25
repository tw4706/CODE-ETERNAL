#pragma once
#include "Scene.h"
#include "FontHandle.h"
#include "Stage/StageData.h"
#include <vector>

/// <summary>
/// ゲームを止めて、行動の説明と短い動画を出す(Aで次へ・閉じる、Bでまとめて閉じる)
/// </summary>
class TutorialCardScene : public Scene
{
public:
	TutorialCardScene(SceneManager& sceneManager, const std::vector<TutorialCardData>& pages);
	~TutorialCardScene();

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	/// <summary>
	/// ページを開いて動画を流し始める
	/// </summary>
	void OpenPage(int page);

	/// <summary>
	/// 動画を止めて消す
	/// </summary>
	void ReleaseMovie();

	/// <summary>
	/// 動画が無いときの砂嵐の枠
	/// </summary>
	void DrawNoSignal(int left, int top, int width, int height) const;

	//出す説明(1枚ずつ)
	std::vector<TutorialCardData> pages_;

	//今のページ
	int page_ = 0;

	//動画のハンドル(無ければ-1)
	int movieHandle_ = -1;

	//出してからのフレームと、ページを開いてからのフレーム
	int frame_ = 0;
	int pageFrame_ = 0;

	//閉じ始めてからのフレーム(-1なら閉じていない)
	int closeFrame_ = -1;

	FontHandle titleFont_;
	FontHandle textFont_;
	FontHandle buttonFont_;
	FontHandle smallFont_;
};
