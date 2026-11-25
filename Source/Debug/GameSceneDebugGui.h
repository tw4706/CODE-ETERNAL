#pragma once
#include "CameraEventEditor.h"
#include <memory>
#include <string>
#include <vector>

class Player;
class EnemyBase;
class PlayerCamera;
class TimeLimit;
class Score;
class EnemySpawner;
class EnemyAttackManager;

/// <summary>
/// ゲームシーンのデバッグ用のGUI
/// </summary>
class GameSceneDebugGui
{
public:
	GameSceneDebugGui();
	~GameSceneDebugGui();

	/// <summary>
	/// プレイヤーの設定
	/// </summary>
	void SetPlayer(const std::shared_ptr<Player>& pPlayer) { pPlayer_ = pPlayer; }

	/// <summary>
	/// ボスの設定
	/// </summary>
	void SetBoss(const std::shared_ptr<EnemyBase>& pBoss) { pBoss_ = pBoss; }

	/// <summary>
	/// 敵の一覧の設定
	/// </summary>
	void SetEnemies(const std::vector<std::shared_ptr<EnemyBase>>* pEnemies) { pEnemies_ = pEnemies; }

	/// <summary>
	/// プレイヤーカメラの設定
	/// </summary>
	void SetPlayerCamera(PlayerCamera* pCamera) { pCamera_ = pCamera; }

	/// <summary>
	/// スコアアタックの設定
	/// </summary>
	/// <param name="pTimeLimit">制限時間</param>
	/// <param name="pScore">スコア</param>
	/// <param name="pSpawner">敵の湧き</param>
	void SetScoreAttack(TimeLimit* pTimeLimit, const Score* pScore, const EnemySpawner* pSpawner);

	/// <summary>
	/// 敵の攻撃マネージャーの設定
	/// </summary>
	void SetAttackManager(const EnemyAttackManager* pAttackManager) { pAttackManager_ = pAttackManager; }

	/// <summary>
	/// ボスの登場演出があるステージかどうかの設定
	/// </summary>
	void SetHasBossIntro(bool hasBossIntro) { hasBossIntro_ = hasBossIntro; }

	/// <summary>
	/// 読み直すCSVのパスの設定
	/// </summary>
	/// <param name="playerParamPath">プレイヤーのパラメータ</param>
	/// <param name="cameraEventParamPath">演出カメラのパラメータ</param>
	void SetCsvPath(const std::wstring& playerParamPath, const std::wstring& cameraEventParamPath);

	/// <summary>
	/// 描画
	/// </summary>
	/// <param name="canStartBossIntro">ボスの登場演出を始められるか</param>
	/// <param name="isPlayingBossIntro">ボスの登場演出の再生中か</param>
	void Draw(bool canStartBossIntro, bool isPlayingBossIntro);

	/// <summary>
	/// ボスの登場演出の再生ボタンが押されたか
	/// </summary>
	bool IsBossIntroRequested() const { return isBossIntroRequested_; }

	/// <summary>
	/// 制限時間を止めているか
	/// </summary>
	bool IsStopTime() const { return isStopTime_; }

	/// <summary>
	/// 敵の湧きを止めているか
	/// </summary>
	bool IsStopSpawn() const { return isStopSpawn_; }

private:
	/// <summary>
	/// 敵の一覧と敵ごとの情報
	/// </summary>
	void DrawEnemyWindow();

	/// <summary>
	/// カメラの調整
	/// </summary>
	void DrawCameraWindow(bool canStartBossIntro, bool isPlayingBossIntro);

	/// <summary>
	/// プレイヤーのパラメータ
	/// </summary>
	void DrawPlayerWindow();

	/// <summary>
	/// 制限時間・スコア・敵の湧き
	/// </summary>
	void DrawScoreAttackWindow();

	/// <summary>
	/// 聞く位置と鳴っている3Dの音
	/// </summary>
	void DrawSoundWindow();

	/// <summary>
	/// 敵の全体の攻撃クールタイムと、攻撃を始めた記録
	/// </summary>
	void DrawAttackWindow();

	/// <summary>
	/// カメラの演出を試す相手を探す
	/// </summary>
	/// <returns>ボスがいればボス、いなければ一番近い敵</returns>
	std::shared_ptr<EnemyBase> FindCameraTarget() const;

private:
	//プレイヤー
	std::shared_ptr<Player> pPlayer_;

	//ボス
	std::weak_ptr<EnemyBase> pBoss_;

	//敵の一覧
	const std::vector<std::shared_ptr<EnemyBase>>* pEnemies_ = nullptr;

	//プレイヤーカメラ
	PlayerCamera* pCamera_ = nullptr;

	//カメラの調整画面
	CameraEventEditor cameraEventEditor_;

	//制限時間
	TimeLimit* pTimeLimit_ = nullptr;

	//スコア
	const Score* pScore_ = nullptr;

	//敵の湧き
	const EnemySpawner* pSpawner_ = nullptr;

	//敵の攻撃マネージャー
	const EnemyAttackManager* pAttackManager_ = nullptr;

	//ボスの登場演出があるステージかどうか
	bool hasBossIntro_ = false;

	//読み直すCSVのパス
	std::wstring playerParamPath_;
	std::wstring cameraEventParamPath_;

	//ボスの登場演出の再生ボタンが押されたか
	bool isBossIntroRequested_ = false;

	//制限時間を止めるか
	bool isStopTime_ = false;

	//敵の湧きを止めるか
	bool isStopSpawn_ = false;
};
