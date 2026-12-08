#pragma once
#include "Scene.h"
#include "FontHandle.h"
#include "Stage/StageData.h"
#include "Fade.h"
#include "Model.h"
#include "NavMesh.h"
#include "NoiseBoard.h"
#include "Camera/PlayerCamera.h"
#include "Camera/DebugCamera.h"
#include "AimAssist.h"
#include "Physics.h"
#include"Stage/Rubble.h"
#include "Event/BossDeathEvent.h"
#include "Event/BossIntroEvent.h"
#include "PlayerHud.h"
#include "Enemy/EnemyParam.h"
#include "GameSceneDebugGui.h"
#include"Stage/NoDisguiseArea.h"
#include "Stage/EnemyTerritory.h"
#include "Notice.h"
#include "StageStartText.h"
#include "ShadowMap.h"
#include "StageHint.h"
#include "Navigator.h"
#include "Event/ParryTutorial.h"
#include "Event/FightTutorial.h"
#include "Event/TutorialMovieRecorder.h"
#include "Stage/Goal.h"
#include "StageEndMenu.h"
#include "Event/BossIntroTrigger.h"
#include "Event/CollapseEvent.h"
#include "ScoreAttack/ScoreAttack.h"
#include "GameSceneDebugDraw.h"
#include "DebugCameraSwitch.h"
#include "Enemy/EnemyAttackManager.h"
#include<memory>
#include<string>
#include<vector>
#include<unordered_map>

class Player;
class Stage;
class Collidable;
class ItemBase;
class ThrowObject;
class EnemyBase;
class Oppressor;
class BossWall;
class GameScene :public Scene
{
	friend struct PlayBotAccess;	//TEMP playtest
public:
	/// <param name="carryAmmo">前のステージから持ち越す弾の合計(-1なら持ち越さない)</param>
	GameScene(SceneManager& sceneManager, const StageInfo& stage, bool isRetry = false, int carryAmmo = -1);
	~GameScene();

	/// <summary>
	/// 準備が済んでいなければ準備してから、フェードインで始める
	/// </summary>
	void Init()override;
	void Update()override;
	void Draw()override;

	/// <summary>
	/// ステージで使うモデルを非同期で読み込み始める
	/// </summary>
	void StartLoad();

	/// <summary>
	/// タイトルのカメラから入る導入の設定(Initより前に呼ぶ)
	/// </summary>
	/// <param name="cameraPos">始めのカメラの位置</param>
	/// <param name="cameraTarget">始めのカメラの注視点</param>
	void SetOpening(const Vector3& cameraPos, const Vector3& cameraTarget);

	/// <summary>
	/// 非同期の読み込みが終わった割合(0〜1)
	/// </summary>
	float GetLoadRate() const;

	/// <summary>
	/// 非同期の読み込みが終わったか
	/// </summary>
	bool IsLoadFinished() const;

	/// <summary>
	/// ステージ・キャラクター・当たり判定などを組み立てる
	/// </summary>
	void Prepare();

	/// <summary>
	/// 組み立てが済んだか
	/// </summary>
	bool IsPrepared() const { return isPrepared_; }

private:
	/// <summary>
	/// このステージで使うモデルのパスを集める
	/// </summary>
	std::vector<std::wstring> CollectModelPaths() const;
	//ゲームの終了状態
	enum class EndType
	{
		Clear,
		GameOver
	};

	void FadeInUpdate();
	void NormalUpdate();
	void FadeOutUpdate();
	void EndUpdate();

	/// <summary>
	/// ボス死亡イベントの更新
	/// </summary>
	void DefeatUpdate();

	/// <summary>
	/// ボス登場イベントの更新
	/// </summary>
	void IntroUpdate();

	/// <summary>
	/// 次のステージにフェードして切り替える
	/// </summary>
	void ChangeToNextStage();

	/// <summary>
	/// リザルトの更新
	/// </summary>
	void ResultUpdate();
	using UpdateFunc_t = void (GameScene::*)();
	UpdateFunc_t update_;

	/// <summary>
	/// 通常描画
	/// </summary>
	void NormalDraw();

	/// <summary>
	/// キャラクターの影をシャドウマップに書き込む
	/// </summary>
	void DrawShadowMap();

	/// <summary>
	/// プレイヤーの横方向の速度を消す
	/// </summary>
	void StopPlayerMove();

	/// <summary>
	/// タイトルから入った直後の白黒を重ねる
	/// </summary>
	void DrawOpening();

	/// <summary>
	/// パリィを教えるスロー中の色抜きと四隅の暗さ
	/// </summary>
	void DrawParrySlow();

	/// <summary>
	/// 説明カードの範囲に初めて入ったら予約し、ナビゲーターが話し終わったら出す
	/// </summary>
	/// <returns>出したらtrue</returns>
	bool UpdateTutorialCard();

	/// <summary>
	/// セーブデータのカメラ感度をカメラに設定する
	/// </summary>
	void ApplyCameraSensitivity();

	/// <summary>
	/// エイムアシストを更新してカメラに設定する
	/// </summary>
	void ApplyAimAssist();

	/// <summary>
	/// 敵を作って置き、当たり判定に登録する
	/// </summary>
	/// <param name="type">敵の種類名</param>
	/// <param name="pos">置く位置</param>
	/// <returns>作った敵。作れなかったらnullptr</returns>
	std::shared_ptr<EnemyBase> AddEnemy(const std::string& type, const Vector3& pos);

	/// <summary>
	/// アイテムを作って置き、当たり判定に登録する
	/// </summary>
	/// <param name="placement">アイテムの配置</param>
	void AddItem(const ItemPlacement& placement);

	/// <summary>
	/// 投げられる物を作って置き、当たり判定に登録する
	/// </summary>
	/// <param name="placement">物の配置</param>
	void AddThrowObject(const ThrowPlacement& placement);

	/// <summary>
	/// 湧き地点から敵を補充する
	/// </summary>
	void UpdateSpawner();

	/// <summary>
	/// 倒した敵の位置に確率でアイテムを落とす
	/// </summary>
	/// <param name="pos">落とす位置</param>
	void DropItemFromEnemy(const Vector3& pos);

	/// <summary>
	/// ゲームの終了をチェックする
	/// </summary>
	void CheckGameEnd();

	/// <summary>
	/// 気付かれているかでBGMを切り替える
	/// </summary>
	void UpdateBgm();

	/// <summary>
	/// ボスを屋上に戻して登場演出を始める
	/// </summary>
	void StartBossIntro();

	/// <summary>
	/// 崩す演出の開始
	/// </summary>
	void StartCollapse();

	/// <summary>
	/// ゲームの終了を開始
	/// </summary>
	void StartEnd(EndType type);
private:
	//フレームカウンタ
	int frameCount_;

	//遊んでいるステージ
	StageInfo stage_;

	//ステージの配置データ
	StageData stageData_;

	//先読みしたモデルのパス
	std::vector<std::wstring> preloadPaths_;

	//組み立てが済んだか
	bool isPrepared_ = false;

	//プレイヤー
	std::shared_ptr<Player>pPlayer_;

	//ステージ
	std::shared_ptr<Stage>pStage_;

	//敵
	std::vector<std::shared_ptr<EnemyBase>> enemies_;

	//ボス
	std::shared_ptr<EnemyBase> pBoss_;

	EnemyAttackManager attackManager_;

	//変装できないエリア
	NoDisguiseArea noDisguiseArea_;

	//敵の持ち場
	EnemyTerritory enemyTerritory_;

	//ゴールとゴールを守る敵
	Goal goal_;

	//キャラクターの影用のシャドウマップ
	ShadowMap shadowMap_;

	//終わったあとの表示
	StageEndMenu endMenu_;

	//ボスの登場演出のきっかけ
	BossIntroTrigger bossIntroTrigger_;

	//ボスが壁を壊す演出
	CollapseEvent collapseEvent_;

	//スコアアタック
	ScoreAttack scoreAttack_;

	//デバッグ表示
	GameSceneDebugDraw debugDraw_;

	//デバッグカメラの切り替え
	DebugCameraSwitch debugCameraSwitch_;

	//敵の種類ごとのパラメータ
	std::unordered_map<std::string, EnemyParam> enemyParams_;

	//ナビメッシュ
	NavMesh navMesh_;

	//プレイヤー追従カメラ
	PlayerCamera playerCamera_;

	//エイムアシスト
	AimAssist aimAssist_;

	//デバッグ用カメラ
	DebugCamera debugCamera_;

	//当たり判定
	Physics physics_;

	//プレイヤーのHUD
	PlayerHud hud_;

	//フェード
	Fade fade_;

	//音のイベント
	NoiseBoard noiseBoard_;
	//アイテム
	std::vector<std::shared_ptr<ItemBase>> items_;

	//投げられる物
	std::vector<std::shared_ptr<ThrowObject>> throwObjects_;

	//フェードアウトの後に進むシーン
	std::shared_ptr<Scene> nextScene_;

	//ボスの死亡イベント
	BossDeathEvent defeatEvent_;

	//ボスの登場イベント
	BossIntroEvent introEvent_;

	//デバッグ用のGUI
	GameSceneDebugGui debugGui_;

	//画面の上に出すお知らせ
	Notice notice_;

	//ステルスのステージの始めに出すMISSION START
	StageStartText startText_;

	//範囲に入ったら画面の下に出すヒント
	StageHint stageHint_;

	//ナビゲーターの通信(画面下の字幕と声)
	Navigator navigator_;

	//初めての突きでパリィを教える
	ParryTutorial parryTutorial_;

	//初めて敵が迫ったときと蹴れるときに戦い方を教える
	FightTutorial fightTutorial_;

	//説明カードの動画を録るときにプレイヤーを動かす
	TutorialMovieRecorder movieRecorder_;

	//説明カードを出したか
	std::vector<bool> isCardShown_;

	//範囲に入って、ナビゲーターが話し終わるのを待っている説明カード(-1なら無し)
	int pendingCard_ = -1;

	//敵の更新の前に、変装中に走っていたかと変装の残り時間を覚えておく(見破られたかを見る)
	bool wasZombieRunning_ = false;
	float lastDisguiseTimer_ = 0.0f;

	//パリィを教える間の画面を写し取る画像
	int slowScreen_ = -1;

	//リトライで始めたかどうか
	bool isRetry_ = false;

	//前のステージから持ち越した弾の合計(マガジンと予備)。-1なら持ち越さず、最初の弾数で始める
	//リトライでは、このステージに入ったときの弾数でやり直す
	int carryAmmo_ = -1;

	//タイトルのカメラから入る導入をするか
	bool hasOpening_ = false;

	//導入の始めのカメラの位置と注視点
	Vector3 openingCameraPos_;
	Vector3 openingCameraTarget_;

	//導入が始まってからのフレーム
	int openingFrame_ = 0;

	//導入で画面を写し取る画像
	int openingScreen_ = -1;

	//気付かれているときのBGMを続ける残り時間
	float alertBgmTimer_ = 0.0f;

	//ボス戦のBGMにしたかどうか
	bool isBossBattle_ = false;

	//終わりのジングルを鳴らしたかどうか
	bool isEndJingle_ = false;
};

