#include "GameScene.h"
#include "SceneManager.h"
#include "DebugScene.h"
#include "PauseScene.h"
#include "StageSelectScene.h"
#include "TutorialCardScene.h"
#include"Game.h"
#include "Collidable.h"
#include "Component/MoveComponent.h"
#include "Collider/SphereCollider.h"
#include "Collider/CapsuleCollider.h"
#include "Stage/Stage.h"
#include "Stage/BossWall.h"
#include "Player/Player.h"
#include "Weapon/Pistol.h"
#include "Weapon/Knife.h"
#include "Player/Disguise.h"
#include "Model.h"
#include "Enemy/Oppressor.h"
#include "Enemy/EnemyFactory.h"
#include "ScoreAttack/Item/TimeOrb.h"
#include "ScoreAttack/Item/BulletItem.h"
#include "ScoreAttack/Item/HealthItem.h"
#include "Player/PlayerParam.h"
#include "Enemy/EnemyParam.h"
#include "Stage/StageData.h"
#include "Stage/ThrowObject.h"
#include "Input.h"
#include "GameTime.h"
#include "EffectManager.h"
#include "ScreenEffect.h"
#include "SaveData.h"
#include "SoundManager.h"
#include "DebugRenderer.h"
#include "MovieCapture.h"
#include "EffekseerForDXLib.h"
#include <DxLib.h>
#include <algorithm>
#include <cassert>
#include <cmath>

namespace
{
	//カメラ感度の倍率が1.0になる段階
	constexpr float kBaseSensitivity = 5.0f;

	//気付かれなくなってから通常のBGMに戻すまでの時間
	constexpr float kAlertBgmHoldTime = 3.0f;

	//スタート時にプレイヤーとカメラが向く角度
	constexpr float kPlayerStartYaw = DX_PI_F;

	//スコアアタックで GAME OVER を見せてからリザルトへ進むまでの時間
	constexpr float kGameOverToResultTime = 2.0f;

	//ステージの床面の中心を合わせる位置
	const Vector3 kStageCenterPos = { 0.0f, 0.0f, 0.0f };

	//タイトルのカメラからプレイヤーのカメラへ寄せる時間(秒)
	constexpr float kOpeningCameraTime = 2.5f;

	//導入で白黒から色に戻すフレーム数と、始めの白黒と暗さ
	constexpr int kOpeningFadeFrame = 90;
	constexpr int kOpeningMonoCb = -15;
	constexpr int kOpeningMonoCr = -25;
	constexpr int kOpeningDarkAlpha = 110;

	//パリィを教えるスロー中の色抜きの濃さと、四隅を暗くする段の数・幅・濃さ
	constexpr int kSlowMonoAlpha = 180;
	constexpr int kSlowEdgeStep = 16;
	constexpr int kSlowEdgeWidth = 10;
	constexpr int kSlowEdgeAlpha = 160;

	//これより残っていた変装が解けたら、時間切れではなく見破られたとみなす(秒)
	constexpr float kSeenTimerMargin = 0.1f;

	//ナビゲーターのセリフを呼ぶ名前
	const char* const kParryEvent = "Parry";
	const char* const kSeenEvent = "Seen";
	const char* const kAimEvent = "Aim";
	const char* const kKickEvent = "Kick";

	//CSVのパス
	const wchar_t* const kPlayerParamPath = L"data/CSV/PlayerParam.csv";

	const wchar_t* const kEnemyParamPath = L"data/CSV/EnemyParam.csv";

	const wchar_t* const kCameraEventParamPath = L"data/CSV/CameraEventParam.csv";

	//投げられる物が着地できる範囲(外周1マスの壁の内側の端のマス座標)
	constexpr float kThrowAreaMinCell = 0.5f;
	constexpr float kThrowAreaMaxCellX = 18.5f;
	constexpr float kThrowAreaMaxCellY = 14.5f;

	//ステージ一覧(ゴールのあとに切り替えるステージを探す)
	const wchar_t* const kStageListPath = L"data/CSV/StageList.csv";

	//湧かせる敵の種類
	const std::string kSpawnNormalType = "TZombie";
	const std::string kSpawnYariType = "YariZombie";

	/// <summary>
	/// 更新して、死んだものを当たり判定から外して消す
	/// </summary>
	/// <param name="objects">更新するもの</param>
	/// <param name="physics">当たり判定</param>
	/// <param name="onDead">死んだときに呼ぶ処理</param>
	template<class T, class OnDead>
	void UpdateAndRemoveDead(std::vector<std::shared_ptr<T>>& objects, Physics& physics, OnDead onDead)
	{
		for (auto& pObj : objects)
		{
			pObj->Update();

			if (pObj->IsDead())
			{
				physics.Exit(pObj);
				onDead(*pObj);
			}
		}
		objects.erase(std::remove_if(objects.begin(), objects.end(),
			[](const auto& pObject) {return pObject->IsDead(); }), objects.end());
	}
}

GameScene::GameScene(SceneManager& sceneManager, const StageInfo& stage, bool isRetry, int carryAmmo) :
	Scene(sceneManager),
	update_(&GameScene::FadeInUpdate),
	frameCount_(0),
	stage_(stage),
	isRetry_(isRetry),
	carryAmmo_(carryAmmo)
{
	pPlayer_ = std::make_shared<Player>();
	pStage_ = std::make_shared<Stage>();
}

GameScene::~GameScene()
{
	//フォグと背景色はDxLib全体の設定なので、ほかのシーンに残らないように戻す
	SetFogEnable(false);
	SetBackgroundColor(0, 0, 0);

	if (openingScreen_ != -1) DeleteGraph(openingScreen_);
	if (slowScreen_ != -1) DeleteGraph(slowScreen_);

	//非同期で読み込んだモデルを解放する
	for (const std::wstring& path : preloadPaths_)
	{
		Model::ReleasePreload(path);
	}
}

void GameScene::Init()
{
	if (!isPrepared_) Prepare();

	frameCount_ = 0;

	//タイトルの背景に使うので、遊んだステージを覚えておく
	SaveData& saveData = sceneManager_.GetSaveData();
	if (saveData.GetLastStageId() != stage_.id && !MovieCapture::IsRequested())
	{
		saveData.SetLastStageId(stage_.id);
		saveData.Save();
	}

	//タイトルから入るときはフェードせず、カメラを寄せる
	if (hasOpening_)
	{
		update_ = &GameScene::NormalUpdate;
		playerCamera_.StartOpening(openingCameraPos_, openingCameraTarget_, kOpeningCameraTime);
	}
	else
	{
		//真っ暗からフェードインする
		fade_.StartFadeIn();
	}

	//開始のセリフ。リトライでは出さない
	if (!isRetry_) navigator_.Start();

	//ステルスのステージはMISSION STARTを出す
	startText_.Init();
	if (stageData_.hasGoal) startText_.Start();

	//影の初期化
	shadowMap_.Init();

	attackManager_.Init();

	//フォグ。背景色をフォグと同じ色にして、遠くの建物が空に溶けるようにする
	const StageData& stageData = stageData_;
	if (stageData.hasFog)
	{
		SetBackgroundColor(stageData.fogColorR, stageData.fogColorG, stageData.fogColorB);
		SetFogEnable(true);
		SetFogColor(stageData.fogColorR, stageData.fogColorG, stageData.fogColorB);
		SetFogStartEnd(stageData.fogStartCells * pStage_->GetCellSize(), stageData.fogEndCells * pStage_->GetCellSize());
	}
}

void GameScene::StartLoad()
{
	if (!preloadPaths_.empty()) return;

	preloadPaths_ = CollectModelPaths();
	for (const std::wstring& path : preloadPaths_)
	{
		Model::Preload(path);
	}
}

float GameScene::GetLoadRate() const
{
	if (preloadPaths_.empty()) return 1.0f;

	int loadedNum = 0;
	for (const std::wstring& path : preloadPaths_)
	{
		if (Model::IsLoaded(path)) loadedNum++;
	}
	return static_cast<float>(loadedNum) / preloadPaths_.size();
}

bool GameScene::IsLoadFinished() const
{
	return GetLoadRate() >= 1.0f;
}

std::vector<std::wstring> GameScene::CollectModelPaths() const
{
	const StageData stageData = LoadStageData(stage_);

	std::vector<std::wstring> paths;
	auto add = [&paths](const wchar_t* path)
		{
			if (!path || path[0] == L'\0') return;
			if (std::find(paths.begin(), paths.end(), path) != paths.end()) return;
			paths.push_back(path);
		};

	//ステージ
	add(stage_.collisionModelPath.c_str());
	add(stage_.drawModelPath.c_str());

	//プレイヤーと武器と変装
	add(Player::GetModelPath());
	add(Knife::GetModelPath());
	add(Pistol::GetModelPath());
	add(Disguise::GetModelPath());

	//配置される敵
	for (const auto& placement : stageData.enemies)
	{
		add(EnemyFactory::GetModelPath(placement.type));
	}

	//湧く敵
	if (!stage_.spawnPath.empty())
	{
		add(EnemyFactory::GetModelPath(kSpawnNormalType));
		add(EnemyFactory::GetModelPath(kSpawnYariType));
	}

	//ステルスステージのがれき
	if (stageData.hasRubble)
	{
		add(stageData.rubble.collisionModelPath.c_str());
		add(stageData.rubble.drawModelPath.c_str());
	}

	//ボスが壊す壁
	if (stageData.hasBossWall)
	{
		add(stageData.bossWall.drawModelPath.c_str());
		add(stageData.bossWall.brokenModelPath.c_str());
	}

	//ステージ崩し演出用のボス
	if (stageData.hasCollapse)
	{
		add(Oppressor::GetModelPath());
	}

	//置かれるアイテム
	for (const auto& placement : stageData.items)
	{
		if (placement.type == "TimeOrb") add(TimeOrb::GetModelPath());
	}

	//敵が落とすアイテム
	if (stageData.timeLimit > 0.0f)
	{
		add(BulletItem::GetModelPath());
		add(HealthItem::GetModelPath());
	}

	//投げられる物
	for (const auto& placement : stageData.throwObjects)
	{
		add(ThrowObject::GetModelPath(placement.type));
	}

	return paths;
}

void GameScene::Prepare()
{
	if (isPrepared_) return;
	isPrepared_ = true;

	//終了時のメニュー画面の初期化
	endMenu_.Init();

	//お知らせの初期化
	notice_.Init();

	PlayerParam playerParam = LoadPlayerParam(kPlayerParamPath);
	enemyParams_ = LoadEnemyParams(kEnemyParamPath);
	playerCamera_.SetEventParams(LoadCameraEventParams(kCameraEventParamPath));
	stageData_ = LoadStageData(stage_);
	const StageData& stageData = stageData_;

	//モデルのパスを渡してからステージを初期化
	pStage_->SetCollisionModelPath(stage_.collisionModelPath);
	pStage_->SetDrawModelPath(stage_.drawModelPath);
	pStage_->Init();
	for (const std::wstring& material : stageData.hiddenMaterials)
	{
		pStage_->HideMaterial(material);
	}

	//パラメータを渡してからプレイヤーを初期化
	pPlayer_->SetParam(playerParam);
	pPlayer_->Init();

	//前のステージから弾を持ち越すときは、持っていた弾数に置き換える
	if (carryAmmo_ >= 0) pPlayer_->SetTotalAmmo(carryAmmo_);

	//プレイヤーの物理挙動の設定
	pPlayer_->SetPhysics(&physics_);

	//ステージの床面の中心を合わせる
	pStage_->PlaceCenterAt(kStageCenterPos);

	//がれき・ボスが壊す壁・壁を壊す演出用のボス
	collapseEvent_.Init(stageData, *pStage_, enemyParams_, physics_);

	//プレイヤーをスタートのマスに置く
	pPlayer_->SetPos(pStage_->CellToWorld(stageData.playerStart.x, stageData.playerStart.y));

	//ナビメッシュの作成
	navMesh_.Build(pStage_->GetModelHandle());

	//カメラの初期化
	playerCamera_.SetPlayer(pPlayer_);
	playerCamera_.SetStageModelHandle(pStage_->GetModelHandle());
	playerCamera_.Init();
	ApplyCameraSensitivity();

	//スタート時はプレイヤーとカメラをステージの奥へ向ける(向きを決めたステージはその向き)
	float startYaw = kPlayerStartYaw;
	if (stageData.hasPlayerFacing)
	{
		const Cell& start = stageData.playerStart;
		const Cell& facing = stageData.playerFacing;
		startYaw = Character::DirToYaw(pStage_->CellToWorld(start.x + facing.x, start.y + facing.y) - pStage_->CellToWorld(start.x, start.y));
	}
	pPlayer_->SetRotate(Vector3(0.0f, startYaw, 0.0f));
	playerCamera_.SetRotation(startYaw, playerCamera_.GetPitch());
	pPlayer_->SetCamera(&playerCamera_);
	pPlayer_->SetNoiseBoard(&noiseBoard_);

	//当たり判定の登録
	physics_.Entry(pPlayer_);

	//敵の生成
	enemies_.clear();
	enemyTerritory_.Clear();
	for (const auto& placement : stageData.enemies)
	{
		//マス座標をワールド座標に直す
		std::vector<Vector3> patrolPoints;
		for (const auto& cell : placement.patrolCells)
		{
			patrolPoints.push_back(pStage_->CellToWorld(cell.x, cell.y));
		}

		//最初の巡回ポイントに置く
		auto pEnemy = AddEnemy(placement.type, patrolPoints.front());
		if (!pEnemy) continue;

		pEnemy->SetDebugName(placement.id);

		pEnemy->SetPatrolRoute(patrolPoints, placement.patrolState);
		pEnemy->SetDebugIdle(stageData.isEnemyDebugIdle);

		//最初に向く方向
		const Cell& startCell = placement.patrolCells.front();
		Vector3 facing = pStage_->CellToWorld(startCell.x + placement.facing.x, startCell.y + placement.facing.y) - patrolPoints.front();
		pEnemy->SetRotate(Vector3(0.0f, Character::DirToYaw(facing), 0.0f));

		//ゴールを守る敵の追加
		if (placement.isGoalGuard) goal_.AddGuard(pEnemy);

		//持ち場の追加
		if (placement.hasArea) enemyTerritory_.Add(pEnemy, placement.areaMin, placement.areaMax, *pStage_);
	}

	physics_.Entry(pStage_);

	//プレイヤーのHUD
	hud_.Init();

	//スコアアタックの初期化
	scoreAttack_.Init(stageData, stage_, *pStage_);

	//アイテムの配置
	items_.clear();
	for (const auto& placement : stageData.items)
	{
		AddItem(placement);
	}

	//投げられる物の配置
	throwObjects_.clear();
	for (const auto& placement : stageData.throwObjects)
	{
		AddThrowObject(placement);
	}

	if (pBoss_) pBoss_->SetThrowObjects(&throwObjects_);

	//ボス戦では床の血だまりを出さない
	pPlayer_->SetBloodFloorEnabled(pBoss_ == nullptr);

	//ゴールの初期化
	goal_.Init(stageData, *pStage_);

	//変装できないエリア
	noDisguiseArea_.Init(stageData, *pStage_);

	//範囲に入ったら出すヒント
	stageHint_.Init();
	std::vector<StageHint::Zone> hintZones;
	for (const HintZone& hint : stageData.hints)
	{
		const Vector3 corner1 = pStage_->CellToWorld(hint.min.x - 0.5f, hint.min.y - 0.5f);
		const Vector3 corner2 = pStage_->CellToWorld(hint.max.x + 0.5f, hint.max.y + 0.5f);
		StageHint::Zone zone;
		zone.min = Vector3((std::min)(corner1.x, corner2.x), corner1.y, (std::min)(corner1.z, corner2.z));
		zone.max = Vector3((std::max)(corner1.x, corner2.x), corner1.y, (std::max)(corner1.z, corner2.z));
		zone.buttons = hint.buttons;
		zone.actions = hint.actions;
		zone.note = hint.note;
		zone.clearType = StageHint::ToClearType(hint.clear);
		hintZones.push_back(zone);
	}
	stageHint_.SetZones(std::move(hintZones));

	//ナビゲーターのセリフ。範囲はヒントと同じくマスの端まで広げる
	navigator_.Init();
	std::vector<Navigator::Line> naviLines;
	for (const NaviLineData& navi : stageData.naviLines)
	{
		const Vector3 corner1 = pStage_->CellToWorld(navi.min.x - 0.5f, navi.min.y - 0.5f);
		const Vector3 corner2 = pStage_->CellToWorld(navi.max.x + 0.5f, navi.max.y + 0.5f);
		Navigator::Line line;
		line.trigger = navi.trigger;
		line.min = Vector3((std::min)(corner1.x, corner2.x), corner1.y, (std::min)(corner1.z, corner2.z));
		line.max = Vector3((std::max)(corner1.x, corner2.x), corner1.y, (std::max)(corner1.z, corner2.z));
		line.delay = navi.delay;
		line.text = navi.text;
		line.voicePath = navi.voicePath;
		naviLines.push_back(line);
	}
	navigator_.SetLines(std::move(naviLines));

	//説明カードはリトライでは出さない。パリィの教え方はリトライでも出す
	isCardShown_.assign(stageData.cards.size(), isRetry_);
	parryTutorial_.SetEnabled(stageData.hasParryTutorial);
	fightTutorial_.SetEnabled(stageData.hasFightTutorial);

	//ボスの演出トリガーの初期化
	bossIntroTrigger_.Init(stageData.bossIntro, *pStage_, stageData.hasBossIntro && !isRetry_);

	//ボスは着地点の上空で隠しておく
	if (bossIntroTrigger_.IsEnabled())
	{
		//ボスがいる場合
		if (pBoss_)
		{
			const BossIntroData& intro = stageData.bossIntro;
			Vector3 skyPos = pStage_->CellToWorld(intro.start.x, intro.start.y);
			skyPos.y += intro.startHeight;
			pBoss_->SetPos(skyPos);
			pBoss_->SetHidden(true);
		}
	}

	//デバッグ用のGUIに見せるものを渡す
	debugGui_.SetPlayer(pPlayer_);
	debugGui_.SetBoss(pBoss_);
	debugGui_.SetEnemies(&enemies_);
	debugGui_.SetPlayerCamera(&playerCamera_);
	debugGui_.SetHasBossIntro(stageData.hasBossIntro);
	debugGui_.SetCsvPath(kPlayerParamPath, kCameraEventParamPath);
	debugGui_.SetAttackManager(&attackManager_);

	//スコアアタックステージの場合
	if (scoreAttack_.IsEnabled())
	{
		//デバッグ描画をスコアアタック用の描画にする
		debugGui_.SetScoreAttack(&scoreAttack_.GetTimeLimit(), &scoreAttack_.GetScore(), scoreAttack_.GetSpawner());
	}
}

void GameScene::Update()
{
	fade_.Update();

	//導入の白黒を戻す
	if (hasOpening_ && openingFrame_ < kOpeningFadeFrame) openingFrame_++;

	(this->*update_)();

	//動ける間以外は足音を止める
	if (update_ != &GameScene::NormalUpdate) pPlayer_->StopFootstep();

	UpdateBgm();

	//MISSION STARTは動けるようになってから進める
	if (update_ == &GameScene::NormalUpdate && !(hasOpening_ && playerCamera_.IsReturning()))
	{
		startText_.Update();
	}

	//説明カードの動画を録るときは、決めたとおりに動かす
	if (MovieCapture::IsRequested() && update_ == &GameScene::NormalUpdate)
	{
		movieRecorder_.Update(*pPlayer_, playerCamera_, *pStage_, enemies_);
	}

	//カメラの前向き(水平)
	Vector3 forward = playerCamera_.GetCameraTarget() - playerCamera_.GetPos();
	forward.y = 0.0f;

	//カメラの右向き
	const Vector3 right = Vector3{ 0.0f, 1.0f, 0.0f }.Cross(forward).Normalize();

	SoundManager::GetInstance().SetListener(pPlayer_->GetPos(), right);

#ifdef _DEBUG

	//音のデバッグ描画の更新
	debugDraw_.UpdateNoise(noiseBoard_, GameTime::GetDeltaTime());
#endif

	//音のイベントはこのフレームで終わり
	noiseBoard_.Clear();
}

void GameScene::UpdateBgm()
{
	SoundManager& sound = SoundManager::GetInstance();

	//終わりのジングルのあとは、リザルトが開くまで何も流さない
	if (isEndJingle_)
	{
		if (scoreAttack_.IsResultOpen()) sound.PlayBgm(SoundManager::BgmType::Result);
		return;
	}

	if (scoreAttack_.IsEnabled())
	{
		sound.PlayBgm(scoreAttack_.IsResultOpen() ? SoundManager::BgmType::Result : SoundManager::BgmType::ScoreAttack);
		return;
	}

	//ボスが気付いたらボス戦にする(登場演出があるときは演出の始めから)
	if (pBoss_ && !isBossBattle_ && pBoss_->GetBlackboard().isAlert) isBossBattle_ = true;
	if (isBossBattle_)
	{
		sound.PlayBgm(SoundManager::BgmType::Boss);
		return;
	}

	//動ける間だけ、気付いている敵がいるかを調べる
	if (update_ == &GameScene::NormalUpdate)
	{
		const bool isAlert = std::any_of(enemies_.begin(), enemies_.end(), [](const auto& pEnemy)
			{
				return !pEnemy->IsHidden() && !pEnemy->IsDying() && pEnemy->GetBlackboard().isAlert;
			});

		if (isAlert)
		{
			alertBgmTimer_ = kAlertBgmHoldTime;
		}
		else
		{
			alertBgmTimer_ = (std::max)(alertBgmTimer_ - GameTime::GetDeltaTime(), 0.0f);
		}
	}

	//2曲を流し続け、気付かれている間だけ音量を入れ替える
	sound.SetBgmSubActive(alertBgmTimer_ > 0.0f);
	sound.PlayBgm(SoundManager::BgmType::Game, SoundManager::BgmType::GameAlert);
}

void GameScene::Draw()
{
	NormalDraw();

	fade_.Draw();
}

void GameScene::FadeInUpdate()
{
	//カメラの更新
	playerCamera_.Update();

	if (!fade_.IsFading())
	{
		update_ = &GameScene::NormalUpdate;
	}
}

void GameScene::NormalUpdate()
{
	//ポーズ画面を上に積む
	if (Input::GetInstance().IsTriggered("pause"))
	{
		pPlayer_->StopFootstep();
		sceneManager_.PushScene(std::make_shared<PauseScene>(sceneManager_, stage_, carryAmmo_));
		return;
	}

	//説明カードを出したら、閉じるまでゲームを止める
	if (UpdateTutorialCard())
	{
		pPlayer_->StopFootstep();
		return;
	}

	pPlayer_->UpdateFootstep();

	frameCount_++;

#ifdef _DEBUG

	//デバッグカメラの切り替えの更新
	debugCameraSwitch_.Update(debugCamera_, playerCamera_);

	//フラグが立っているならプレイヤーの動きを止める
	if (debugCameraSwitch_.IsStopPlayerRequested())StopPlayerMove();
#endif

	//ポーズで変えたカメラ感度の反映
	ApplyCameraSensitivity();

	//エイムアシストの反映
	ApplyAimAssist();

	//デバッグカメラの切り替えの更新
	debugCameraSwitch_.UpdateCamera(debugCamera_, playerCamera_);

	//変装できないエリアの判定
	noDisguiseArea_.Update(*pPlayer_);
	if (noDisguiseArea_.IsDiscovered())
	{
		//変装が見破られたお知らせをする
		notice_.Show(goal_.IsGuarded() ? L"変装を見破られた！ 出口を守る敵を倒せ" : L"変装を見破られた！");
	}

	//お知らせの時間を減らす
	notice_.Update(GameTime::GetDeltaTime());

	{
		//クリア条件のための生きている敵の位置
		std::vector<Vector3> enemyPositions;
		for (const auto& pEnemy : enemies_)
		{
			if (!pEnemy->IsDying()) enemyPositions.push_back(pEnemy->GetPos());
		}

		//プレイヤーがいる範囲のヒントに切り替える
		stageHint_.Update(pPlayer_->GetPos(), pPlayer_->GetDisguise().IsDisguising(), enemyPositions, GameTime::GetRealDeltaTime());

		//決定ボタンでナビゲーターのセリフを送る
		//蹴りと掴みの振りほどきも同じボタンなので、蹴れるときと掴まれているときはそちらを優先して送らない
		if (Input::GetInstance().IsTriggered("next") && !pPlayer_->CanKick() && !pPlayer_->IsGrabbed())
		{
			navigator_.Skip();
		}

		//ナビゲーターの通信
		navigator_.Update(pPlayer_->GetPos(), GameTime::GetRealDeltaTime());

		//持ち場にいる敵だけ、説明が終わってから気づく
		enemyTerritory_.Update(pPlayer_->GetPos(), navigator_.IsTalking() || pendingCard_ >= 0);
	}

	//プレイヤーの更新→デバッグカメラのモードがFreeのときはプレイヤーの更新を止める
	if (debugCameraSwitch_.GetMode() != DebugCameraSwitch::Mode::Free)
	{
		//説明カードの前のセリフの間は立ち止まらせる
		pPlayer_->SetInputLock(pendingCard_ >= 0);
		pPlayer_->Update();
	}

	//変装中に走って敵に見破られたら、ナビゲーターが一言
	if (pPlayer_->GetDisguise().IsEnded() && wasZombieRunning_ && lastDisguiseTimer_ > kSeenTimerMargin && !noDisguiseArea_.IsDiscovered())
	{
		navigator_.PlayEvent(kSeenEvent);
	}

	//敵が音を聞く
	for (auto& pEnemy : enemies_)
	{
		pEnemy->Hear(noiseBoard_.GetNoises());
	}

	//敵の攻撃マネージャーの更新
	attackManager_.Update();

	//敵の更新の前の変装の様子を覚えておく
	wasZombieRunning_ = pPlayer_->IsZombieRunning();
	lastDisguiseTimer_ = pPlayer_->GetDisguise().GetDisguiseTimer();

	//敵の更新
	UpdateAndRemoveDead(enemies_, physics_, [this](const EnemyBase& enemy) { DropItemFromEnemy(enemy.GetPos()); });

	//初めての突きでパリィを教える
	parryTutorial_.Update(enemies_, *pPlayer_, GameTime::GetRealDeltaTime());
	if (parryTutorial_.IsStarted())
	{
		stageHint_.ShowPrompt(L"LB", L"パリィ");
		if (!isRetry_) navigator_.PlayEvent(kParryEvent);
	}
	if (parryTutorial_.IsEnded()) stageHint_.HidePrompt();

	//初めて敵が迫ったときと蹴れるときに戦い方を教える
	fightTutorial_.Update(enemies_, *pPlayer_, GameTime::GetRealDeltaTime());
	switch (fightTutorial_.GetStartedStep())
	{
	case FightTutorial::Step::Aim:
		stageHint_.ShowPrompt(L"LT", L"構える");
		if (!isRetry_) navigator_.PlayEvent(kAimEvent);
		break;
	case FightTutorial::Step::Shoot:
		stageHint_.ShowPrompt(L"RT", L"頭を撃つ");
		break;
	case FightTutorial::Step::Kick:
		stageHint_.ShowPrompt(L"A", L"蹴り");
		if (!isRetry_) navigator_.PlayEvent(kKickEvent);
		break;
	default:
		break;
	}
	if (fightTutorial_.IsEnded()) stageHint_.HidePrompt();

	//減った敵を湧き地点から生成する
	if (scoreAttack_.HasSpawner() && debugCameraSwitch_.GetMode() != DebugCameraSwitch::Mode::Free && !debugGui_.IsStopSpawn())
	{
		UpdateSpawner();
	}

	//当たり判定
	physics_.Update();

	//アイテムの更新
	//取られて消えたアイテムをこのフレームのうちに外すため、当たり判定の後に行う
	UpdateAndRemoveDead(items_, physics_, [](const ItemBase&) {});

	//投げられる物の更新
	UpdateAndRemoveDead(throwObjects_, physics_, [](const ThrowObject&) {});

	//HUDの更新
	hud_.Update(*pPlayer_, GameTime::GetDeltaTime());

	//スコアアタックの更新
	if (debugCameraSwitch_.GetMode() != DebugCameraSwitch::Mode::Free)
	{
		scoreAttack_.Update(GameTime::GetDeltaTime(), enemies_, debugGui_.IsStopTime());

		//スコアアタックが有効かつ時間切れの場合
		if (scoreAttack_.IsTimeUp()&&scoreAttack_.IsEnabled())
		{
			//プレイヤーの動きを止める
			StopPlayerMove();

			//リザルトを開く
			scoreAttack_.OpenResult(true, sceneManager_.GetSaveData());

			//更新をリザルトUpdateに遷移
			update_ = &GameScene::ResultUpdate;
			return;
		}
	}

	//壁を壊す演出の更新
	collapseEvent_.Update();

	//がれきに触れたら壁を壊す演出を始める
	if (collapseEvent_.IsTriggered())
	{
		StartCollapse();
		return;
	}

	//ボス演出トリガーの更新
	bossIntroTrigger_.Update(pPlayer_->GetPos());

	//トリガーが有効かつボスがいる時に
	if (bossIntroTrigger_.IsTriggered() && pBoss_)
	{
		//演出を開始する
		StartBossIntro();
	}

	//ゴールのチェック
	CheckGameEnd();
}

void GameScene::ResultUpdate()
{
	//スコアアタックのリザルトの更新
	auto next = scoreAttack_.UpdateResult(GameTime::GetDeltaTime());

	//次がNoneの場合は何もしない
	if (next == Result::Choice::None)return;

	//リトライを選択した場合は再度ゲームシーンへ
	if (next == Result::Choice::Retry)
	{
		nextScene_ = std::make_shared<GameScene>(sceneManager_, stage_, true, carryAmmo_);
	}
	else
	{
		//そうでない場合はステージセレクトシーンへ遷移
		nextScene_ = std::make_shared<StageSelectScene>(sceneManager_);
	}

	fade_.StartFadeOut();
	update_ = &GameScene::FadeOutUpdate;
}

void GameScene::StopPlayerMove()
{
	//プレイヤーを止めている間に滑り続けないよう横方向の速度を消す
	pPlayer_->StopMove();
}

void GameScene::ApplyCameraSensitivity()
{
	//段階を倍率に変換する
	const SaveData& saveData = sceneManager_.GetSaveData();
	float yawRate = saveData.GetCameraSensitivityX() / kBaseSensitivity;
	float pitchRate = saveData.GetCameraSensitivityY() / kBaseSensitivity;

	playerCamera_.SetSensivirity(yawRate, pitchRate);
}

void GameScene::ApplyAimAssist()
{
	//段階を0~1の強さに変換する
	const SaveData& saveData = sceneManager_.GetSaveData();
	float strength = static_cast<float>(saveData.GetAimAssistLevel()) / SaveData::kMaxAimAssistLevel;

	aimAssist_.Update(*pPlayer_, playerCamera_, enemies_, physics_, strength);
	playerCamera_.SetAimAssist(aimAssist_.GetRateScale(), aimAssist_.GetYawAdd(), aimAssist_.GetPitchAdd());
}

std::shared_ptr<EnemyBase> GameScene::AddEnemy(const std::string& type, const Vector3& pos)
{
	//種類に合ったパラメータを探す
	auto paramIt = enemyParams_.find(type);
	assert(paramIt != enemyParams_.end() && "EnemyParam.csvにない敵の種類です");
	if (paramIt == enemyParams_.end()) return nullptr;

	auto pEnemy = EnemyFactory::Create(type);
	if (!pEnemy) return nullptr;

	//パラメータを渡してから初期化する
	pEnemy->SetParam(paramIt->second);
	pEnemy->Init();
	pEnemy->SetPlayer(pPlayer_);
	pEnemy->SetStageModelHandle(pStage_->GetModelHandle());
	pEnemy->SetNavMesh(&navMesh_);
	pEnemy->SetPos(pos);

	//攻撃マネージャーの設定
	pEnemy->SetAttackManager(&attackManager_);

	enemies_.push_back(pEnemy);
	physics_.Entry(pEnemy);

	if (pEnemy->IsBoss()) pBoss_ = pEnemy;

	return pEnemy;
}

void GameScene::AddThrowObject(const ThrowPlacement& placement)
{
	auto pObject = std::make_shared<ThrowObject>(placement.type, placement.dir == "EW");
	pObject->Init();
	pObject->SetPos(pStage_->CellToWorld(placement.cell.x, placement.cell.y));

	//外周の壁の内側にだけ落とす
	const Vector3 areaA = pStage_->CellToWorld(kThrowAreaMinCell, kThrowAreaMinCell);
	const Vector3 areaB = pStage_->CellToWorld(kThrowAreaMaxCellX, kThrowAreaMaxCellY);
	const Vector3 areaMin((std::min)(areaA.x, areaB.x), 0.0f, (std::min)(areaA.z, areaB.z));
	const Vector3 areaMax((std::max)(areaA.x, areaB.x), 0.0f, (std::max)(areaA.z, areaB.z));
	pObject->SetLandArea(areaMin, areaMax);

	physics_.Entry(pObject);
	throwObjects_.push_back(pObject);
}

void GameScene::UpdateSpawner()
{
	//スコアアタックの敵のスポナーの更新
	auto request = scoreAttack_.UpdateSpawn(GameTime::GetDeltaTime(), static_cast<int>(enemies_.size()), pPlayer_->GetPos());

	//リクエストがない場合は何もしない
	if (!request)return;

	auto pEnemy = AddEnemy(request->type, request->pos);
	if (!pEnemy) return;

	//湧いた敵は最初からプレイヤーを追う
	pEnemy->SetAlwaysChase(true);

	//プレイヤーの方を向いて出てくる
	pEnemy->SetRotate(Vector3(0.0f, Character::DirToYaw(pPlayer_->GetPos() - request->pos), 0.0f));
}

void GameScene::AddItem(const ItemPlacement& placement)
{
	std::shared_ptr<ItemBase> pItem;
	if (placement.type == "TimeOrb")
	{
		pItem = std::make_shared<TimeOrb>(placement.value, scoreAttack_.GetTimeLimit());
	}
	assert(pItem && "知らないアイテムの種類です");
	if (!pItem) return;

	pItem->Init();
	pItem->SetPos(pStage_->CellToWorld(placement.cell.x, placement.cell.y));
	physics_.Entry(pItem);
	items_.push_back(pItem);
}

void GameScene::DropItemFromEnemy(const Vector3& pos)
{
	//スコアアタック以外のステージでは何もしない
	if (!scoreAttack_.IsEnabled())return;

	std::shared_ptr<ItemBase> pItem;

	//スコアアタックからドロップアイテムを受け取る
	pItem = scoreAttack_.CreateDropItem();

	//アイテムがない場合は何もしない
	if (!pItem)return;

	//アイテムの初期化
	pItem->Init();
	pItem->SetPos(pos);
	physics_.Entry(pItem);
	items_.push_back(pItem);
}

void GameScene::CheckGameEnd()
{
	//ボスを倒したら撃破演出へ進める
	if (pBoss_ && pBoss_->IsDying())
	{
		defeatEvent_.Init(pBoss_, fade_, playerCamera_);
		update_ = &GameScene::DefeatUpdate;
		return;
	}

	if (pPlayer_->IsDying())
	{
		StartEnd(EndType::GameOver);
		return;
	}

	if (goal_.IsReached(pPlayer_->GetPos()))
	{
		//ゴールを守る敵が残っている間は出られない
		if (goal_.IsGuarded())
		{
			notice_.Show(L"出口を守る敵を倒せ");
			return;
		}

		//ゴールに着いた光
		EffectManager::GetInstance().Play(EffectManager::EffectType::GoalReach, goal_.GetPos());

		//次のステージがあるときはクリアにせず、フェードして切り替える
		if (!stage_.nextStageId.empty())
		{
			ChangeToNextStage();
			return;
		}
		StartEnd(EndType::Clear);
	}
}

void GameScene::StartBossIntro()
{
	const BossIntroData& intro = stageData_.bossIntro;

	//ボスを屋上に戻す
	Vector3 roofPos = pStage_->CellToWorld(intro.start.x, intro.start.y);
	roofPos.y += intro.startHeight;
	pBoss_->SetPos(roofPos);

	//プレイヤーを止めて登場演出へ
	StopPlayerMove();
	isBossBattle_ = true;
	introEvent_.Init(pBoss_, playerCamera_, intro, pPlayer_->GetPos(), pStage_->CellToWorld(intro.land.x, intro.land.y));
	update_ = &GameScene::IntroUpdate;
}

void GameScene::StartCollapse()
{
	//プレイヤーを止めて崩す演出を開始
	StopPlayerMove();

	introEvent_.Init(collapseEvent_.GetOppressor(), playerCamera_, collapseEvent_.GetIntroData(), pPlayer_->GetPos(), collapseEvent_.GetLandPos(), false);

	update_ = &GameScene::IntroUpdate;
}

void GameScene::StartEnd(EndType type)
{
	//プレイヤーの動きを止める
	StopPlayerMove();

	endMenu_.Open(type == EndType::Clear ? StageEndMenu::Type::Clear : StageEndMenu::Type::GameOver, !scoreAttack_.IsEnabled());

	//BGMを止めて終わりのジングルを鳴らす
	isEndJingle_ = true;
	SoundManager::GetInstance().PlayJingle(type == EndType::Clear ? SoundManager::BgmType::GameClear : SoundManager::BgmType::GameOver);
	update_ = &GameScene::EndUpdate;
}

void GameScene::ChangeToNextStage()
{
	//プレイヤーの動きを止める
	StopPlayerMove();

	//ステージ一覧から切り替え先を探して、フェードアウトして始める
	for (const StageInfo& stage : LoadStageList(kStageListPath))
	{
		if (stage.id != stage_.nextStageId) continue;

		//フェードアウトの間に次のステージを先読みする。弾は持ち越す
		auto pNext = std::make_shared<GameScene>(sceneManager_, stage, false, pPlayer_->GetTotalAmmo());
		pNext->StartLoad();
		nextScene_ = pNext;
		fade_.StartFadeOut();
		update_ = &GameScene::FadeOutUpdate;
		return;
	}

	assert(false && "切り替え先のステージがステージ一覧にありません");
	StartEnd(EndType::Clear);
}

void GameScene::FadeOutUpdate()
{
	//暗くなりきったら次のシーンへ
	if (fade_.IsFadeOutEnd())
	{
		sceneManager_.ChangeScene(nextScene_);
	}
}

void GameScene::EndUpdate()
{
	playerCamera_.Update();

	auto choice = endMenu_.Update(GameTime::GetDeltaTime());

	//スコアアタックは GAME OVER を少し見せてから、リザルトへ
	if (scoreAttack_.IsEnabled())
	{
		if (endMenu_.GetTime() >= kGameOverToResultTime)
		{
			//メニューを閉じる
			endMenu_.Close();

			//リザルトを表示
			scoreAttack_.OpenResult(false, sceneManager_.GetSaveData());
			update_ = &GameScene::ResultUpdate;
		}
		return;
	}

	//何も入っていない場合は何もしない
	if (choice == StageEndMenu::Choice::None)return;

	//選んだ先へフェードアウトする
	if (choice == StageEndMenu::Choice::Retry)
	{
		nextScene_ = std::make_shared<GameScene>(sceneManager_, stage_, true, carryAmmo_);
	}
	else
	{
		nextScene_ = std::make_shared<StageSelectScene>(sceneManager_);
	}

	fade_.StartFadeOut();
	update_ = &GameScene::FadeOutUpdate;
}

void GameScene::DefeatUpdate()
{
	playerCamera_.Update();
	pBoss_->Update();
	defeatEvent_.Update();

	if (defeatEvent_.IsEnd())
	{
		StartEnd(EndType::Clear);
	}
}

void GameScene::IntroUpdate()
{
	playerCamera_.Update();
	introEvent_.Update();
	collapseEvent_.UpdateEvent(introEvent_, navMesh_, *pPlayer_);

	//通常カメラで見せる演出では止まった絵にならないよう、プレイヤーは立ち止まらせたまま動かし、敵はアニメーションだけ進める
	if (!introEvent_.IsUsingEventCamera())
	{
		pPlayer_->SetInputLock(true);
		pPlayer_->Update();
		for (auto& pEnemy : enemies_) pEnemy->UpdateAnimationOnly();
	}

	//演出が終了したら通常に戻す
	if (introEvent_.IsEnd())
	{
		update_ = &GameScene::NormalUpdate;
	}
}

void GameScene::DrawShadowMap()
{
	shadowMap_.BeginDraw(pPlayer_->GetPos());

	if (!defeatEvent_.IsHidePlayer())
	{
		pPlayer_->DrawShadow();
	}

	for (auto& pEnemy : enemies_)
	{
		pEnemy->DrawShadow();
	}

	//壁を壊す演出用のボスの影
	collapseEvent_.DrawShadow();

	shadowMap_.EndDraw();
}

void GameScene::SetOpening(const Vector3& cameraPos, const Vector3& cameraTarget)
{
	hasOpening_ = true;
	openingCameraPos_ = cameraPos;
	openingCameraTarget_ = cameraTarget;
	openingFrame_ = 0;
}

void GameScene::DrawOpening()
{
	if (!hasOpening_ || openingFrame_ >= kOpeningFadeFrame) return;

	if (openingScreen_ == -1)
	{
		openingScreen_ = MakeGraph(Game::kScreenWidth, Game::kScreenHeight);
	}

	//今の画面を写し取って白黒にし、だんだん薄くして重ねる
	GetDrawScreenGraph(0, 0, Game::kScreenWidth, Game::kScreenHeight, openingScreen_);
	GraphFilter(openingScreen_, DX_GRAPH_FILTER_MONO, kOpeningMonoCb, kOpeningMonoCr);

	const float rate = 1.0f - static_cast<float>(openingFrame_) / kOpeningFadeFrame;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	DrawGraph(0, 0, openingScreen_, false);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kOpeningDarkAlpha * rate));
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Game::BlackColor(), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

bool GameScene::UpdateTutorialCard()
{
	const std::vector<TutorialCardData>& cards = stageData_.cards;

	//予約したカードは、関連するセリフを言い終わってから出す
	if (pendingCard_ >= 0)
	{
		if (navigator_.IsTalking()) return false;

		//同じ範囲で続けて書いたカードは、ページとしてまとめて出す
		std::vector<TutorialCardData> pages;
		const TutorialCardData& first = cards[pendingCard_];
		for (size_t i = pendingCard_; i < cards.size(); ++i)
		{
			const TutorialCardData& card = cards[i];
			const bool isSameZone = card.min.x == first.min.x && card.min.y == first.min.y && card.max.x == first.max.x && card.max.y == first.max.y;
			if (!isSameZone) break;
			isCardShown_[i] = true;
			pages.push_back(card);
		}
		pendingCard_ = -1;

		StopPlayerMove();
		sceneManager_.PushScene(std::make_shared<TutorialCardScene>(sceneManager_, pages));
		return true;
	}

	//範囲に初めて入ったカードを予約する
	const Vector3& pos = pPlayer_->GetPos();
	for (size_t i = 0; i < cards.size(); ++i)
	{
		if (isCardShown_[i]) continue;

		//範囲はヒントと同じくマスの端まで広げる
		const TutorialCardData& card = cards[i];
		const Vector3 corner1 = pStage_->CellToWorld(card.min.x - 0.5f, card.min.y - 0.5f);
		const Vector3 corner2 = pStage_->CellToWorld(card.max.x + 0.5f, card.max.y + 0.5f);
		const bool isInside =
			pos.x >= (std::min)(corner1.x, corner2.x) && pos.x <= (std::max)(corner1.x, corner2.x) &&
			pos.z >= (std::min)(corner1.z, corner2.z) && pos.z <= (std::max)(corner1.z, corner2.z);
		if (!isInside) continue;

		pendingCard_ = static_cast<int>(i);
		break;
	}
	return false;
}

void GameScene::DrawParrySlow()
{
	const float rate = (std::max)(parryTutorial_.GetEffectRate(), fightTutorial_.GetEffectRate());
	if (rate <= 0.0f) return;

	if (slowScreen_ == -1)
	{
		slowScreen_ = MakeGraph(Game::kScreenWidth, Game::kScreenHeight);
	}

	//今の画面を写し取って白黒にし、重ねて色を抜く
	GetDrawScreenGraph(0, 0, Game::kScreenWidth, Game::kScreenHeight, slowScreen_);
	GraphFilter(slowScreen_, DX_GRAPH_FILTER_MONO, 0, 0);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kSlowMonoAlpha * rate));
	DrawGraph(0, 0, slowScreen_, false);

	//外ほど濃い枠を重ねて、四隅を暗くする
	const int screenWidth = Game::kScreenWidth;
	const int screenHeight = Game::kScreenHeight;
	for (int i = 0; i < kSlowEdgeStep; ++i)
	{
		const int alpha = static_cast<int>(kSlowEdgeAlpha * rate * (kSlowEdgeStep - i) / kSlowEdgeStep);
		const int inner = i * kSlowEdgeWidth;
		const int outer = inner + kSlowEdgeWidth;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawBox(inner, inner, screenWidth - inner, outer, Game::BlackColor(), true);
		DrawBox(inner, screenHeight - outer, screenWidth - inner, screenHeight - inner, Game::BlackColor(), true);
		DrawBox(inner, outer, outer, screenHeight - outer, Game::BlackColor(), true);
		DrawBox(screenWidth - outer, outer, screenWidth - inner, screenHeight - outer, Game::BlackColor(), true);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void GameScene::NormalDraw()
{
	//キャラクターの影を先にシャドウマップに書いておく
	DrawShadowMap();

	//影の適用
	shadowMap_.Apply();

	if (pStage_)
	{
		pStage_->Draw();
	}
	//がれき・ボスが壊す壁・壁を壊す演出用のボスの描画
	collapseEvent_.Draw();

	//アイテムの描画
	for (auto& pItem : items_)
	{
		pItem->Draw();
	}

	//投げられる物の描画
	for (auto& pObject : throwObjects_)
	{
		pObject->Draw();
	}

	//ゴールの描画(動画を録るときは出さない)
	if (!MovieCapture::IsRequested()) goal_.Draw();

	//影の解除
	shadowMap_.Unapply();

	//敵の描画
	for (auto& pEnemy : enemies_)
	{
		pEnemy->Draw();
	}

	//変装できないエリアの範囲
	noDisguiseArea_.Draw();

#ifdef _DEBUG

	//グリッドのデバッグ描画
	debugDraw_.DrawGrid();
	//プレイヤーが乗っているナビメッシュのポリゴンId
	int playerPolygonId = navMesh_.FindPolygonId(pPlayer_->GetPos());
	navMesh_.Draw(playerPolygonId);
	physics_.DebugDraw();

	//デバッグ描画のインスタンスの取得
	DebugRenderer& debug = DebugRenderer::GetInstance();

	//外から見ているときはプレイヤーカメラの位置と向いている方向を描く
	if (debugCameraSwitch_.GetMode() != DebugCameraSwitch::Mode::None)
	{
		const unsigned int cameraColor = GetColor(0, 255, 255);
		debug.Sphere(playerCamera_.GetPos(), 5.0f, cameraColor, false, DebugCategory::Camera);
		debug.Line(playerCamera_.GetPos(), playerCamera_.GetCameraTarget(), cameraColor, DebugCategory::Camera);
	}

	//音のデバッグ描画
	debugDraw_.DrawNoise();

	//敵の攻撃権のデバッグ描画
	debugDraw_.DrawAttack(attackManager_, enemies_, pPlayer_->GetPos());

	//頼まれた3Dのデバッグ描画をまとめて描く
	debug.Draw3D();

	debug.Text(Game::WhiteColor(), L"GameScene");
	debug.Text(Game::WhiteColor(), L"FRAME:%d", frameCount_);

	//デバッグカメラ中は操作方法を出す
	if (debugCameraSwitch_.GetMode() == DebugCameraSwitch::Mode::Free)
	{
		debug.Text(Game::WhiteColor(), L"DEBUG CAMERA:カメラ操作 (F1で戻る F2でプレイ)");
		debug.Text(Game::WhiteColor(), L"矢印:移動 E/Q:上下 LShift:速く 右ドラッグ:見回す");
	}
	else if (debugCameraSwitch_.GetMode() == DebugCameraSwitch::Mode::Play)
	{
		debug.Text(Game::WhiteColor(), L"DEBUG CAMERA:プレイ中 (F1で戻る F2でカメラ操作)");
	}

	//頼まれた文字をまとめて描く
	debug.Draw2D();

	//種類ごとのオン/オフ
	debug.DrawGui();

	//敵・カメラ・プレイヤー・スコアアタックの調整画面
	debugGui_.Draw(update_ == &GameScene::NormalUpdate, update_ == &GameScene::IntroUpdate);
	if (debugGui_.IsBossIntroRequested())
	{
		StartBossIntro();
	}

#endif

	//プレイヤーの描画を隠すフラグが立っていたら描画しない
	if (!defeatEvent_.IsHidePlayer())
	{
		//プレイヤーの描画
		pPlayer_->Draw();

		//投げ飛ばされたときなどの画面演出
		ScreenEffect::Draw();

		//タイトルから入った直後の白黒
		DrawOpening();

		//パリィを教えるスロー中の色抜き
		DrawParrySlow();

		//動画を録るとき・登場・撃破・フィニッシュ・タイトルからの導入の演出中はHUDとヒントを出さない
		const bool isEvent = MovieCapture::IsRequested() || update_ == &GameScene::IntroUpdate ||
			update_ == &GameScene::DefeatUpdate || pPlayer_->IsFinishing() ||
			(hasOpening_ && playerCamera_.IsReturning());

		//プレイヤーのHUD
		if (!isEvent)
		{
			hud_.Draw(*pPlayer_);
		}
		else if (pPlayer_->IsFinishing())
		{
			//フィニッシュ中も連打の表示だけは出す
			hud_.DrawMashPrompt();
		}

		//敵が気づきかけている・見つけた瞬間の「！」(いったん出さない。戻すときはコメントを外す)
		//if (!isEvent)
		//{
		//	for (const auto& pEnemy : enemies_)
		//	{
		//		pEnemy->DrawAlertMarker();
		//	}
		//}

		//ゴールの方向の目印
		if (!isEvent)
		{
			goal_.DrawMarker(pPlayer_->GetPos());
		}

		//範囲のヒント
		if (!isEvent)
		{
			stageHint_.Draw();
		}

		//MISSION START
		if (!isEvent)
		{
			startText_.Draw();
		}

		if (!MovieCapture::IsRequested())
		{
			//お知らせ
			notice_.Draw();

			//ナビゲーターの字幕
			navigator_.Draw();
		}
	}

	//スコアアタックの描画
	scoreAttack_.Draw();

	//終わったあとの表示
	endMenu_.Draw();
}
