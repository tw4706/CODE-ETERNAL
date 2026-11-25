#pragma once
#include <memory>
#include <string>

class EnemyBase;

/// <summary>
/// 種類名から敵を作る(種類名を書く場所をここだけにする)
/// </summary>
namespace EnemyFactory
{
	/// <summary>
	/// 種類名から敵を作る
	/// </summary>
	/// <param name="type">敵の種類名(EnemyParam.csvのType)</param>
	/// <returns>作った敵。知らない種類ならnullptr</returns>
	std::shared_ptr<EnemyBase> Create(const std::string& type);

	/// <summary>
	/// 種類名から敵のモデルのパスを返す
	/// </summary>
	/// <param name="type">敵の種類名</param>
	/// <returns>モデルのパス。知らない種類ならnullptr</returns>
	const wchar_t* GetModelPath(const std::string& type);
}
