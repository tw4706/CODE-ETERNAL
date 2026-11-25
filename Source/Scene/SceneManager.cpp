#include "SceneManager.h"
#include "Scene.h"
#include "GameObject.h"

SceneManager::SceneManager(SaveData& saveData) :
	saveData_(saveData)
{
}

SceneManager::~SceneManager()
{
}

void SceneManager::ResetScene(std::shared_ptr<Scene> scene)
{
	requests_.push_back([this, scene]()
		{
			scenes_.clear();
			scenes_.push_back(scene);
			scene->Init();
		});
}

void SceneManager::ChangeScene(std::shared_ptr<Scene> scene)
{
	requests_.push_back([this, scene]()
		{
			//シーンが空の場合は
			if (scenes_.empty())
			{
				//少なくとも1つは積まれている状態にする
				scenes_.push_back(scene);
			}
			else
			{
				scenes_.back() = scene;
			}
			scene->Init();
		});
}

void SceneManager::PushScene(std::shared_ptr<Scene> scene)
{
	requests_.push_back([this, scene]()
		{
			scenes_.push_back(scene);
			scene->Init();
		});
}

void SceneManager::PopScene()
{
	requests_.push_back([this]()
		{
			if (!scenes_.empty())
			{
				scenes_.pop_back();
			}
		});
}

void SceneManager::Update()
{
	//前のフレームまでに要求されたシーンの切り替えを反映
	ApplyRequests();

	//シーンが無い場合は何もしない
	if (scenes_.empty()) return;

	//末尾の要素のみUpdateする
	scenes_.back()->Update();
}

void SceneManager::ApplyRequests()
{
	//反映中(Init内など)に新しい要求が積まれても壊れないよう、取り出してから実行する
	auto requests = std::move(requests_);
	requests_.clear();

	for (auto& request : requests)
	{
		request();
	}
}

void SceneManager::Draw()
{
	for (auto& scene : scenes_)
	{
		scene->Draw();
	}
}
