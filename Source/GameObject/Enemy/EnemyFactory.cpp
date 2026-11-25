#include "EnemyFactory.h"
#include "Enemy/EnemyBase.h"
#include "Enemy/TZombie.h"
#include "Enemy/YariZombie.h"
#include "Enemy/Oppressor.h"
#include <cassert>

namespace EnemyFactory
{
	/// <summary>
	/// 敵の作成
	/// </summary>
	/// <param name="type">敵の種類</param>
	/// <returns></returns>
	std::shared_ptr<EnemyBase> Create(const std::string& type)
	{
		if (type == "TZombie") return std::make_shared<TZombie>();
		if (type == "YariZombie") return std::make_shared<YariZombie>();
		if (type == "Oppressor") return std::make_shared<Oppressor>();

		assert(false && "知らない敵の種類です");
		return nullptr;
	}

	/// <summary>
	/// モデルのパスの取得
	/// </summary>
	/// <param name="type">種類ごとのパスの名前</param>
	/// <returns></returns>
	const wchar_t* GetModelPath(const std::string& type)
	{
		if (type == "TZombie") return TZombie::GetModelPath();
		if (type == "YariZombie") return YariZombie::GetModelPath();
		if (type == "Oppressor") return Oppressor::GetModelPath();
		return nullptr;
	}
}
