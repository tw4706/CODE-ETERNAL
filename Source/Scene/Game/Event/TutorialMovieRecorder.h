#pragma once
#include <memory>
#include <string>
#include <vector>

class Player;
class PlayerCamera;
class Stage;
class EnemyBase;
struct Cell;

/// <summary>
/// 説明カードの動画を録るために、チュートリアルでプレイヤーを決めたとおりに動かす
/// </summary>
class TutorialMovieRecorder
{
public:
	/// <summary>
	/// 1フレーム進めて、次のフレームの入力を決める
	/// </summary>
	void Update(Player& player, PlayerCamera& camera, const Stage& stage, const std::vector<std::shared_ptr<EnemyBase>>& enemies);

private:
	/// <summary>
	/// プレイヤーを置いて、向きとカメラを合わせる
	/// </summary>
	void PlacePlayer(Player& player, PlayerCamera& camera, const Stage& stage, const Cell& cell, const Cell& facing);

	/// <summary>
	/// 変装して見張りの横を歩いて抜ける
	/// </summary>
	void UpdateDisguise();

	/// <summary>
	/// 槍ゾンビの突きをはじいて蹴る
	/// </summary>
	void UpdateParry(const Player& player, const std::vector<std::shared_ptr<EnemyBase>>& enemies);

	//置いてからのフレーム数
	int frame_ = -1;

	//保存を始めたか
	bool isCapturing_ = false;

	//はじいたフレームと蹴ったフレーム(-1ならまだ)
	int parryFrame_ = -1;
	int kickFrame_ = -1;
};
