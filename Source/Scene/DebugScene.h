#pragma once
#include "Scene.h"
#include "Fade.h"
#include "Stage/StageData.h"
#include <memory>
#include <vector>

/// <summary>
/// デバッグ用のシーン選択
/// 遊ぶステージかカスタマイズを選んで次のシーンに進む
/// </summary>
class DebugScene :public Scene
{
public:
	DebugScene(SceneManager& sceneManager);
	~DebugScene();

	void Init()override;
	void Update()override;
	void Draw()override;

private:
	/// <summary>
	/// ステージとカスタマイズを合わせた項目の数
	/// </summary>
	int GetItemNum() const;

private:
	//選べるステージの一覧
	std::vector<StageInfo> stages_;

	//選んでいる項目の番号
	int cursor_ = 0;

	//フェード
	Fade fade_;

	//フェードアウトの後に進むシーン
	std::shared_ptr<Scene> nextScene_;
};
