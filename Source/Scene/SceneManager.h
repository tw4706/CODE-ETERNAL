#pragma once
#include<memory>
#include<list>
#include<vector>
#include<functional>

class Input;
class Scene;
class SaveData;

//シーンの管理
class SceneManager
{
public:
	/// <param name="saveData">シーンをまたいで使うセーブデータ</param>
	explicit SceneManager(SaveData& saveData);
	virtual~SceneManager();

	//コピーを禁止
	SceneManager(const SceneManager&) = delete;
	SceneManager& operator=(const SceneManager&) = delete;

	/// <summary>
	/// シーンのリセット
	/// </summary>
	/// <param name="scene">リセットするシーン名</param>
	void ResetScene(std::shared_ptr<Scene>scene);

	/// <summary>
	/// シーンの切り替え
	/// </summary>
	/// <param name="scene">切り替えるシーン名</param>
	void ChangeScene(std::shared_ptr<Scene>scene);

	/// <summary>
	/// シーンを積む
	/// </summary>
	/// <param name="scene">積むシーン名</param>
	void PushScene(std::shared_ptr<Scene>scene);

	/// <summary>
	/// 最後に積んだシーンを外す
	/// </summary>
	void PopScene();

	/// <summary>
	/// シーンの更新
	/// </summary>
	void Update();

	/// <summary>
	/// シーンの描画
	/// </summary>
	void Draw();

	/// <summary>
	/// セーブデータの取得
	/// </summary>
	SaveData& GetSaveData() { return saveData_; }

	//TEMP playtest: top scene
	std::shared_ptr<Scene> GetTopScene() const { return scenes_.empty() ? nullptr : scenes_.back(); }

private:
	/// <summary>
	/// 溜まっているシーンの切り替え要求を反映する
	/// </summary>
	void ApplyRequests();

private:
	//シーンのリスト
	std::list<std::shared_ptr<Scene>>scenes_;

	//まだ反映していないシーンの切り替え要求
	std::vector<std::function<void()>> requests_;

	//セーブデータの参照
	SaveData& saveData_;
};

