//===========================================================
// 【一時的なコード】自動プレイによるデバッグ検証用ボット
// 起動オプション「-playtest 出力フォルダ」のときだけ動く
//===========================================================
#include "PlayBot.h"
#include "SceneManager.h"
#include "Scene.h"
#include "TitleScene.h"
#include "StageSelectScene.h"
#include "PauseScene.h"
#include "TutorialCardScene.h"
#include "Game/GameScene.h"
#include "Player/Player.h"
#include "Enemy/EnemyBase.h"
#include "Weapon/Pistol.h"
#include "Stage/Stage.h"
#include "PathFind/AStarPathFinder.h"
#include "PathFind/FunnelPathSmoother.h"
#include "Input.h"
#include "Game.h"
#include "Matrix4x4.h"
#include <DxLib.h>
#include <shellapi.h>
#include <cstdio>
#include <share.h>
#include <io.h>
#include <cstdarg>
#include <csignal>
#include <cstdlib>
#include <cmath>
#include <map>
#include <set>
#include <deque>
#include <vector>
#include <string>
#include <algorithm>

#pragma comment(lib, "Shell32.lib")

//各シーンの中身を見るためのアクセス役(各シーンでfriend指定している)
struct PlayBotAccess
{
	static void Title(TitleScene& titleScene, bool isNew);
	static void Select(StageSelectScene& selectScene, bool isNew);
	static void Game(GameScene& gameScene, bool isNew);
	static std::string GameUpdateName(GameScene& gameScene);
	static void NormalPlay(GameScene& gameScene);
	static void Navigate(GameScene& gameScene, const Vector3& target);
	static void Engage(GameScene& gameScene, EnemyBase& enemy);
	static void AimAt(GameScene& gameScene, const Vector3& point);
	static void MoveWorld(GameScene& gameScene, Vector3 dir, float power);
	static std::vector<Vector3> FindPath(GameScene& gameScene, const Vector3& from, const Vector3& to);
	static void CheckAnomaly(GameScene& gameScene);
	static void Status(GameScene& gameScene);
};

namespace
{
	enum class Mode { Play, Suicide, PauseToSelect };
	const char* ModeName(Mode mode)
	{
		switch (mode)
		{
		case Mode::Play: return "Play";
		case Mode::Suicide: return "Suicide";
		case Mode::PauseToSelect: return "PauseToSelect";
		}
		return "?";
	}

	struct Macro
	{
		std::string action;	//空なら待つだけ
		int wait;			//押した後に待つフレーム
	};

	struct Perf
	{
		double max = 0.0;
		double sum = 0.0;
		int count = 0;
		int slow = 0;	//33ms超え
	};

	struct State
	{
		bool enabled = false;
		std::wstring outDir;
		FILE* log = nullptr;
		long long frame = 0;
		bool finished = false;

		//入力
		std::vector<std::string> pressed;
		std::vector<std::string> lastPressed;
		Vector3 stick;

		//決めた操作の列
		std::deque<Macro> macro;
		int macroWait = 0;
		int menuCooldown = 0;
		int idleInMenu = 0;

		//スクリーンショット
		bool shotRequested = false;
		std::string shotTag;
		int shotCount = 0;

		//シーン
		const Scene* lastTop = nullptr;
		std::weak_ptr<Scene> lastTopWeak;
		std::string lastSceneName;

		//タイトル
		int titleVisits = 0;
		bool creditDone = false;
		int creditTimer = 0;

		//ステージ選択
		std::deque<int> selectQueue = { 2, 1 };	//ScoreAttack, Stage1
		bool tipTested = false;
		int selectVisits = 0;

		//ゲーム
		std::weak_ptr<Scene> gameWeak;
		Mode mode = Mode::Play;
		std::string stageId;
		int gameFrames = 0;
		int normalFrames = 0;
		std::map<std::string, std::deque<Mode>> intents;
		std::map<std::string, int> deaths;
		std::map<std::string, bool> god;
		bool retryAsPlay = false;
		std::string lastUpdateName;
		int lastHp = -1;
		size_t lastEnemyNum = 0;
		float startY = 0.0f;

		//経路
		std::vector<Vector3> path;
		size_t pathIndex = 0;
		int replanTimer = 0;
		Vector3 pathGoal;
		Vector3 stuckPos;
		int stuckTimer = 0;
		int stuckCount = 0;

		//戦闘
		int attackCooldown = 0;
		int shootCooldown = 0;
		int parryCooldown = 0;
		int reloadCooldown = 0;
		float pitchSign = 1.0f;
		float lastPitchErr = 0.0f;
		int pitchGrow = 0;
		std::string targetName;
		float targetDist = 0.0f;
		int shots = 0;
		int knifes = 0;
		int kicks = 0;
		int parries = 0;

		//イベント
		bool pauseTested = false;
		bool pauseToSelectStarted = false;
		int offMeshFrames = 0;
		bool fellLogged = false;
		std::set<const void*> badEnemies;
		int scoreResults = 0;
		int endTimer = 0;
		bool endHandled = false;
		bool endIsGameOver = false;
		int resultTimer = 0;
		bool timeoutLogged = false;
		int wanderTimer = 0;
		Vector3 wanderPos;
		bool hasWander = false;

		//処理落ち
		std::map<std::string, Perf> perf;
		std::string perfKey = "Boot";
		int hitchLogs = 0;

		//まとめ
		std::vector<std::string> issues;
	};
	State botState;

	//---------------------------------------------------------
	// 入力
	//---------------------------------------------------------
	bool WasPressed(const char* name)
	{
		return std::find(botState.lastPressed.begin(), botState.lastPressed.end(), name) != botState.lastPressed.end();
	}
	void Hold(const char* name) { botState.pressed.push_back(name); }
	//前のフレームで押していなければ押す(押しっぱなしにならない)
	void Tap(const char* name) { if (!WasPressed(name)) botState.pressed.push_back(name); }
	//メニュー用。間隔をあけて押す
	bool MenuTap(const char* name, int cooldown = 14)
	{
		if (botState.menuCooldown > 0) return false;
		Tap(name);
		botState.menuCooldown = cooldown;
		return true;
	}

	void RequestShot(const std::string& tag)
	{
		botState.shotRequested = true;
		botState.shotTag = tag;
	}

	void Issue(const char* format, ...)
	{
		char message[1024];
		va_list args;
		va_start(args, format);
		vsnprintf(message, sizeof(message), format, args);
		va_end(args);
		botState.issues.push_back(message);
		PlayBot::Log("!!! ISSUE: %s", message);
	}

	bool RunMacro()
	{
		if (botState.macro.empty()) return false;
		if (botState.macroWait > 0)
		{
			botState.macroWait--;
			return true;
		}
		Macro step = botState.macro.front();
		botState.macro.pop_front();
		if (!step.action.empty())
		{
			botState.pressed.push_back(step.action);
			PlayBot::Log("  macro tap %s", step.action.c_str());
		}
		botState.macroWait = step.wait;
		return true;
	}

	std::string SceneName(Scene* pScene)
	{
		if (!pScene) return "None";
		if (dynamic_cast<TitleScene*>(pScene)) return "Title";
		if (dynamic_cast<StageSelectScene*>(pScene)) return "StageSelect";
		if (dynamic_cast<PauseScene*>(pScene)) return "Pause";
		if (dynamic_cast<TutorialCardScene*>(pScene)) return "TutorialCard";
		if (dynamic_cast<GameScene*>(pScene)) return "Game";
		return "Other";
	}

	float Wrap(float angle)
	{
		while (angle > DX_PI_F) angle -= DX_TWO_PI_F;
		while (angle < -DX_PI_F) angle += DX_TWO_PI_F;
		return angle;
	}

	float HDist(const Vector3& a, const Vector3& b)
	{
		Vector3 diff = a - b;
		diff.y = 0.0f;
		return diff.Length();
	}

	bool IsBad(const Vector3& pos)
	{
		return !std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z);
	}

	LONG WINAPI CrashFilter(EXCEPTION_POINTERS* pException)
	{
		PlayBot::Log("!!! CRASH exception=0x%08X addr=%p frame=%lld scene=%s",
			pException->ExceptionRecord->ExceptionCode, pException->ExceptionRecord->ExceptionAddress, botState.frame, botState.lastSceneName.c_str());
		if (botState.log) fflush(botState.log);
		return EXCEPTION_CONTINUE_SEARCH;
	}

	void AbortHandler(int)
	{
		PlayBot::Log("!!! ABORT (assert or abort) frame=%lld scene=%s stage=%s", botState.frame, botState.lastSceneName.c_str(), botState.stageId.c_str());
		if (botState.log) fflush(botState.log);
	}
}

//=============================================================
// 公開
//=============================================================
void PlayBot::ParseCommandLine()
{
	int argc = 0;
	LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	if (!argv) return;
	for (int i = 1; i + 1 < argc; ++i)
	{
		if (std::wstring(argv[i]) != L"-playtest") continue;
		botState.outDir = argv[i + 1];
		botState.enabled = true;
		break;
	}
	LocalFree(argv);
	if (!botState.enabled) return;

	CreateDirectoryW(botState.outDir.c_str(), nullptr);
	CreateDirectoryW((botState.outDir + L"\\shots").c_str(), nullptr);
	botState.log = _wfsopen((botState.outDir + L"\\playlog.txt").c_str(), L"w", _SH_DENYNO);

	//assertはダイアログではなくファイルへ
	FILE* pErrorFile = nullptr;
	pErrorFile = _wfsopen((botState.outDir + L"\\stderr.txt").c_str(), L"w", _SH_DENYNO);
	if (pErrorFile) { _dup2(_fileno(pErrorFile), 2); }
	_set_error_mode(_OUT_TO_STDERR);
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	signal(SIGABRT, AbortHandler);
	SetUnhandledExceptionFilter(CrashFilter);

	//ステージごとの遊び方
	botState.intents["Tutorial"] = { Mode::Play };
	botState.intents["Stage1"] = { Mode::Play, Mode::Suicide, Mode::PauseToSelect };
	botState.intents["BossArena"] = { Mode::Play };
	botState.intents["ScoreAttack"] = { Mode::Play, Mode::Suicide };

	Log("PlayBot start");
}

bool PlayBot::IsEnabled() { return botState.enabled; }
bool PlayBot::IsFinished() { return botState.finished; }

void PlayBot::Log(const char* format, ...)
{
	if (!botState.log) return;
	char message[2048];
	va_list args;
	va_start(args, format);
	vsnprintf(message, sizeof(message), format, args);
	va_end(args);
	fprintf(botState.log, "[%7lld %6.1fs] %s\n", botState.frame, botState.frame / 60.0, message);
	fflush(botState.log);
}

void PlayBot::ReportFrameTime(double ms)
{
	if (!botState.enabled) return;
	Perf& perfData = botState.perf[botState.perfKey];
	perfData.max = (std::max)(perfData.max, ms);
	perfData.sum += ms;
	perfData.count++;
	if (ms > 33.4) perfData.slow++;
	if (ms > 120.0 && botState.frame > 5 && botState.hitchLogs < 60)
	{
		botState.hitchLogs++;
		Log("HITCH %.1fms in %s", ms, botState.perfKey.c_str());
	}
}

void PlayBot::AfterDraw()
{
	if (!botState.enabled || !botState.shotRequested) return;
	botState.shotRequested = false;
	wchar_t path[MAX_PATH];
	std::wstring tag(botState.shotTag.begin(), botState.shotTag.end());
	swprintf_s(path, L"%s\\shots\\%04d_%07lld_%s.png", botState.outDir.c_str(), botState.shotCount++, botState.frame, tag.c_str());
	SaveDrawScreenToPNG(0, 0, Game::kScreenWidth, Game::kScreenHeight, path, 1);
}

void PlayBot::Terminate()
{
	if (!botState.enabled) return;
	Log("==== SUMMARY ====");
	Log("total frames %lld (%.1f min game time)", botState.frame, botState.frame / 3600.0);
	for (auto& [key, perfData] : botState.perf)
	{
		Log("PERF %-28s avg=%.2fms max=%.1fms slow(>33ms)=%d / %d", key.c_str(), perfData.count ? perfData.sum / perfData.count : 0.0, perfData.max, perfData.slow, perfData.count);
	}
	for (auto& [key, deathCount] : botState.deaths) Log("DEATHS %s = %d", key.c_str(), deathCount);
	Log("ISSUES (%d):", static_cast<int>(botState.issues.size()));
	for (auto& issue : botState.issues) Log("  - %s", issue.c_str());
	if (botState.log) fclose(botState.log);
	botState.log = nullptr;
}

void PlayBot::Update(SceneManager& sceneManager)
{
	if (!botState.enabled) return;
	botState.frame++;
	if (botState.menuCooldown > 0) botState.menuCooldown--;

	std::shared_ptr<Scene> top = sceneManager.GetTopScene();
	Scene* pTop = top.get();
	const std::string name = SceneName(pTop);

	const bool isNewTop = botState.lastTopWeak.expired() || botState.lastTopWeak.lock().get() != pTop;
	if (isNewTop)
	{
		Log("SCENE %s -> %s", botState.lastSceneName.c_str(), name.c_str());
		RequestShot("scene_" + name);
		botState.lastTopWeak = top;
		botState.lastSceneName = name;
		botState.idleInMenu = 0;
		botState.menuCooldown = 20;
	}
	botState.perfKey = (name == "Game" || name == "Pause" || name == "TutorialCard") ? (name + ":" + botState.stageId) : name;

	if (!RunMacro() && pTop)
	{
		if (auto* pTitleScene = dynamic_cast<TitleScene*>(pTop))
		{
			PlayBotAccess::Title(*pTitleScene, isNewTop);
		}
		else if (auto* pSelectScene = dynamic_cast<StageSelectScene*>(pTop))
		{
			PlayBotAccess::Select(*pSelectScene, isNewTop);
		}
		else if (auto* pGameScene = dynamic_cast<GameScene*>(pTop))
		{
			const bool isNewGame = botState.gameWeak.expired() || botState.gameWeak.lock().get() != pTop;
			if (isNewGame) botState.gameWeak = top;
			PlayBotAccess::Game(*pGameScene, isNewGame);
		}
		else if (dynamic_cast<TutorialCardScene*>(pTop))
		{
			//カードは少し眺めてからめくる
			botState.idleInMenu++;
			if (botState.idleInMenu > 50) { if (MenuTap("next", 40)) Log("  card next"); }
		}
		else if (dynamic_cast<PauseScene*>(pTop))
		{
			//決めた操作が無いのにポーズが開いたままなら閉じる
			botState.idleInMenu++;
			if (botState.idleInMenu > 180) { MenuTap("back", 60); Log("  pause opened unexpectedly -> back"); }
		}
		else
		{
			MenuTap("back", 60);
		}
	}

	//定期的なスクリーンショット
	if (name == "Game" ? (botState.frame % 600 == 0) : (botState.frame % 300 == 0)) RequestShot("periodic_" + name);

	Input::GetInstance().SetVirtualInput(botState.pressed, botState.stick);
	botState.lastPressed = botState.pressed;
	botState.pressed.clear();
	botState.stick = Vector3();

	//全体の上限(ゲーム内時間で60分)
	if (botState.frame > 60 * 60 * 60 && !botState.finished)
	{
		Issue("global time limit reached (bot could not finish scenario) scene=%s stage=%s", name.c_str(), botState.stageId.c_str());
		botState.finished = true;
	}
}

//=============================================================
// タイトル
//=============================================================
void PlayBotAccess::Title(TitleScene& titleScene, bool isNew)
{
	if (isNew)
	{
		botState.titleVisits++;
		PlayBot::Log("TITLE visit %d", botState.titleVisits);
	}
	if (titleScene.fade_.IsFading()) return;

	using TitleState = TitleScene::TitleState;
	switch (titleScene.state_)
	{
	case TitleState::Intro:
	case TitleState::Press:
		MenuTap("next", 40);
		break;
	case TitleState::Menu:
	{
		int want = 0;
		if (botState.titleVisits == 1 && !botState.creditDone) want = 1;	//クレジット
		if (botState.titleVisits >= 2) want = 2;					//QUIT
		if (titleScene.cursor_ < want) MenuTap("down");
		else if (titleScene.cursor_ > want) MenuTap("up");
		else if (MenuTap("next", 60)) PlayBot::Log("  title select item %d", want);
		break;
	}
	case TitleState::Credit:
		botState.creditTimer++;
		if (botState.creditTimer == 30) RequestShot("credit");
		if (botState.creditTimer > 120 && MenuTap("back", 30))
		{
			botState.creditDone = true;
			PlayBot::Log("  credit closed");
		}
		break;
	default:
		break;
	}
}

//=============================================================
// ステージ選択
//=============================================================
void PlayBotAccess::Select(StageSelectScene& selectScene, bool isNew)
{
	if (isNew)
	{
		botState.selectVisits++;
		botState.tipTested = false;
		PlayBot::Log("SELECT visit %d cursor=%d queue=%d", botState.selectVisits, selectScene.cursor_, static_cast<int>(botState.selectQueue.size()));
	}

	if (selectScene.step_ == StageSelectScene::Step::Briefing)
	{
		botState.idleInMenu++;
		if (botState.idleInMenu == 40) RequestShot("briefing");
		if (!botState.tipTested && botState.idleInMenu > 50)
		{
			if (MenuTap("right", 30)) { botState.tipTested = true; PlayBot::Log("  briefing tip page right"); }
		}
		else if (botState.idleInMenu > 120)
		{
			MenuTap("next", 40);
		}
		return;
	}

	if (selectScene.fade_.IsFading() || selectScene.connectFrame_ >= 0) return;

	if (botState.selectQueue.empty())
	{
		if (MenuTap("back", 60)) PlayBot::Log("  select back to title");
		return;
	}

	const int want = botState.selectQueue.front();
	if (selectScene.cursor_ != want)
	{
		MenuTap("down");
	}
	else if (MenuTap("next", 60))
	{
		PlayBot::Log("  select stage index %d (%s)", want, selectScene.stages_[want].id.c_str());
		botState.selectQueue.pop_front();
	}
}

//=============================================================
// ゲーム
//=============================================================
std::string PlayBotAccess::GameUpdateName(GameScene& gameScene)
{
	if (gameScene.update_ == &GameScene::FadeInUpdate) return "FadeIn";
	if (gameScene.update_ == &GameScene::NormalUpdate) return "Normal";
	if (gameScene.update_ == &GameScene::FadeOutUpdate) return "FadeOut";
	if (gameScene.update_ == &GameScene::EndUpdate) return "End";
	if (gameScene.update_ == &GameScene::DefeatUpdate) return "Defeat";
	if (gameScene.update_ == &GameScene::IntroUpdate) return "Intro";
	if (gameScene.update_ == &GameScene::ResultUpdate) return "Result";
	return "?";
}

void PlayBotAccess::Game(GameScene& gameScene, bool isNew)
{
	Player& player = *gameScene.pPlayer_;

	if (isNew)
	{
		const std::string id = gameScene.stage_.id;
		if (botState.retryAsPlay && id == botState.stageId)
		{
			botState.mode = Mode::Play;
		}
		else
		{
			auto& modeQueue = botState.intents[id];
			if (modeQueue.empty()) botState.mode = Mode::PauseToSelect;
			else { botState.mode = modeQueue.front(); modeQueue.pop_front(); }
		}
		botState.retryAsPlay = false;
		botState.stageId = id;
		botState.gameFrames = 0;
		botState.normalFrames = 0;
		botState.lastUpdateName.clear();
		botState.lastHp = player.GetHP();
		botState.lastEnemyNum = gameScene.enemies_.size();
		botState.startY = player.GetPos().y;
		botState.path.clear();
		botState.replanTimer = 0;
		botState.stuckTimer = 0;
		botState.stuckCount = 0;
		botState.stuckPos = player.GetPos();
		botState.pauseToSelectStarted = false;
		botState.offMeshFrames = 0;
		botState.fellLogged = false;
		botState.badEnemies.clear();
		botState.endTimer = 0;
		botState.endHandled = false;
		botState.resultTimer = 0;
		botState.timeoutLogged = false;
		botState.hasWander = false;
		botState.shots = botState.knifes = botState.kicks = botState.parries = 0;
		PlayBot::Log("GAME START stage=%s mode=%s retry=%d god=%d enemies=%d hp=%d ammo=%d hasGoal=%d score=%d boss=%d",
			id.c_str(), ModeName(botState.mode), gameScene.isRetry_ ? 1 : 0, botState.god[id] ? 1 : 0, static_cast<int>(gameScene.enemies_.size()),
			player.GetHP(), player.GetTotalAmmo(), gameScene.goal_.IsEnabled() ? 1 : 0, gameScene.scoreAttack_.IsEnabled() ? 1 : 0, gameScene.pBoss_ ? 1 : 0);
	}
	botState.gameFrames++;

	const std::string updateName = GameUpdateName(gameScene);
	if (updateName != botState.lastUpdateName)
	{
		PlayBot::Log("STATE %s -> %s (stage=%s hp=%d/%d)", botState.lastUpdateName.c_str(), updateName.c_str(), botState.stageId.c_str(), player.GetHP(), player.GetMaxHP());
		RequestShot("state_" + botState.stageId + "_" + updateName);
		if (updateName == "End")
		{
			botState.endIsGameOver = player.IsDying();
			botState.endTimer = 0;
			botState.endHandled = false;
			PlayBot::Log("END %s stage=%s mode=%s frames=%d shots=%d knife=%d kick=%d parry=%d",
				botState.endIsGameOver ? "GAMEOVER" : "CLEAR", botState.stageId.c_str(), ModeName(botState.mode), botState.normalFrames, botState.shots, botState.knifes, botState.kicks, botState.parries);
			if (botState.endIsGameOver)
			{
				int& deathCount = botState.deaths[botState.stageId];
				deathCount++;
				if (botState.mode == Mode::Play && !gameScene.scoreAttack_.IsEnabled())
				{
					botState.retryAsPlay = true;
					if (deathCount >= 2 && !botState.god[botState.stageId])
					{
						botState.god[botState.stageId] = true;
						PlayBot::Log("  bot died %d times in %s -> god mode for next try", deathCount, botState.stageId.c_str());
					}
				}
			}
		}
		if (updateName == "Result") botState.resultTimer = 0;
		botState.lastUpdateName = updateName;
	}

	CheckAnomaly(gameScene);
	if (botState.gameFrames % 180 == 0) Status(gameScene);

	if (updateName == "Normal")
	{
		botState.normalFrames++;
		NormalPlay(gameScene);
	}
	else if (updateName == "End")
	{
		botState.endTimer++;
		if (!gameScene.scoreAttack_.IsEnabled() && !botState.endHandled && botState.endTimer > 100)
		{
			botState.endHandled = true;
			if (botState.endIsGameOver)
			{
				PlayBot::Log("  end menu: Retry");
				botState.macro.push_back({ "next", 10 });
			}
			else
			{
				PlayBot::Log("  end menu: StageSelect");
				botState.macro.push_back({ "down", 15 });
				botState.macro.push_back({ "next", 10 });
			}
		}
	}
	else if (updateName == "Result")
	{
		botState.resultTimer++;
		if (botState.resultTimer == 30) MenuTap("next", 10);	//カウントアップを飛ばす
		if (botState.resultTimer == 200) RequestShot("result_" + botState.stageId);
		if (botState.resultTimer > 400 && botState.resultTimer % 60 == 0)
		{
			const bool isRetry = (botState.scoreResults == 0);
			if (MenuTap(isRetry ? "next" : "back", 60))
			{
				PlayBot::Log("  result: %s", isRetry ? "Retry" : "StageSelect");
				botState.scoreResults++;
			}
		}
	}
}

void PlayBotAccess::CheckAnomaly(GameScene& gameScene)
{
	Player& player = *gameScene.pPlayer_;
	const Vector3 pos = player.GetPos();

	if (IsBad(pos))
	{
		if (!botState.fellLogged) Issue("player position is NaN/inf stage=%s", botState.stageId.c_str());
		botState.fellLogged = true;
		return;
	}
	if (!botState.fellLogged && pos.y < botState.startY - 300.0f)
	{
		botState.fellLogged = true;
		Issue("player fell below floor stage=%s pos=(%.0f,%.0f,%.0f)", botState.stageId.c_str(), pos.x, pos.y, pos.z);
		RequestShot("fell");
	}

	if (GameUpdateName(gameScene) == "Normal")
	{
		if (gameScene.navMesh_.FindPolygonId(pos) < 0) botState.offMeshFrames++;
		else botState.offMeshFrames = 0;
		if (botState.offMeshFrames == 180)
		{
			Issue("player off navmesh for 3s stage=%s pos=(%.0f,%.0f,%.0f)", botState.stageId.c_str(), pos.x, pos.y, pos.z);
			RequestShot("offmesh");
		}
	}

	for (auto& pEnemy : gameScene.enemies_)
	{
		if (botState.badEnemies.count(pEnemy.get())) continue;
		const Vector3 enemyPos = pEnemy->GetPos();
		if (IsBad(enemyPos) || (!pEnemy->IsHidden() && enemyPos.y < botState.startY - 400.0f))
		{
			botState.badEnemies.insert(pEnemy.get());
			Issue("enemy %s bad position (%.0f,%.0f,%.0f) stage=%s", pEnemy->GetDebugName().c_str(), enemyPos.x, enemyPos.y, enemyPos.z, botState.stageId.c_str());
			RequestShot("enemy_bad");
		}
	}

	if (player.GetHP() != botState.lastHp)
	{
		PlayBot::Log("HP %d -> %d (grabbed=%d)", botState.lastHp, player.GetHP(), player.IsGrabbed() ? 1 : 0);
		if (player.GetHP() < botState.lastHp && player.GetHP() <= 0) RequestShot("death");
		botState.lastHp = player.GetHP();
	}
	if (gameScene.enemies_.size() != botState.lastEnemyNum)
	{
		PlayBot::Log("ENEMIES %d -> %d", static_cast<int>(botState.lastEnemyNum), static_cast<int>(gameScene.enemies_.size()));
		botState.lastEnemyNum = gameScene.enemies_.size();
	}
}

void PlayBotAccess::Status(GameScene& gameScene)
{
	Player& player = *gameScene.pPlayer_;
	const Vector3 pos = player.GetPos();
	int alive = 0, alert = 0;
	for (auto& pEnemy : gameScene.enemies_)
	{
		if (pEnemy->IsDying() || pEnemy->IsHidden()) continue;
		alive++;
		if (pEnemy->IsAlert()) alert++;
	}
	const Pistol* gun = player.GetPistol();
	PlayBot::Log("  [%s %s %s] pos=(%.0f,%.0f,%.0f) hp=%d/%d ammo=%d+%d poly=%d enemies=%d alert=%d target=%s d=%.0f disguise=%d talk=%d god=%d",
		botState.stageId.c_str(), ModeName(botState.mode), botState.lastUpdateName.c_str(), pos.x, pos.y, pos.z, player.GetHP(), player.GetMaxHP(),
		gun ? gun->GetAmmo() : -1, gun ? gun->GetReserveAmmo() : -1, gameScene.navMesh_.FindPolygonId(pos), alive, alert,
		botState.targetName.c_str(), botState.targetDist, player.GetDisguise().IsDisguising() ? 1 : 0, gameScene.navigator_.IsTalking() ? 1 : 0, botState.god[botState.stageId] ? 1 : 0);
}

std::vector<Vector3> PlayBotAccess::FindPath(GameScene& gameScene, const Vector3& from, const Vector3& to)
{
	const auto& polygons = gameScene.navMesh_.GetPolygons();
	const int startId = gameScene.navMesh_.FindPolygonId(from);
	const int goalId = gameScene.navMesh_.FindPolygonId(to);
	if (startId < 0 || goalId < 0) return { to };
	AStarPathFinder pathFinder;
	std::vector<int> ids = pathFinder.FindPath(startId, goalId, polygons);
	if (ids.empty()) return { to };
	FunnelPathSmoother smoother;
	std::vector<Vector3> path = smoother.Smooth(from, to, 30.0f, ids, polygons);
	if (path.size() >= 2) path.erase(path.begin());
	if (path.empty()) path.push_back(to);
	return path;
}

void PlayBotAccess::MoveWorld(GameScene& gameScene, Vector3 dir, float power)
{
	dir.y = 0.0f;
	if (dir.LengthSq() < 0.0001f) return;
	dir = dir.Normalize();

	PlayerCamera& camera = gameScene.playerCamera_;
	float yaw = camera.GetYaw();
	if (!gameScene.pPlayer_->IsAiming())
	{
		//カメラを進む向きへ少しずつ回す(画面が進行方向を映すように)
		yaw += Wrap(Character::DirToYaw(dir) - yaw) * 0.08f;
		camera.SetRotation(yaw, camera.GetPitch() + (-0.15f - camera.GetPitch()) * 0.05f);
	}
	//入力は「カメラの向きで回して反転」されるので、その逆を求める
	Vector3 stick = Matrix4x4::RotateY(-yaw).TransformDirection(dir) * -1.0f;
	stick.y = 0.0f;
	botState.stick = stick * power;
}

void PlayBotAccess::Navigate(GameScene& gameScene, const Vector3& target)
{
	Player& player = *gameScene.pPlayer_;
	const Vector3 pos = player.GetPos();

	if (botState.replanTimer <= 0 || HDist(target, botState.pathGoal) > 100.0f || botState.path.empty())
	{
		botState.path = FindPath(gameScene, pos, target);
		botState.pathIndex = 0;
		botState.replanTimer = 90;
		botState.pathGoal = target;
	}
	botState.replanTimer--;

	while (botState.pathIndex + 1 < botState.path.size() && HDist(pos, botState.path[botState.pathIndex]) < 50.0f) botState.pathIndex++;
	const Vector3 next = botState.path[botState.pathIndex];
	if (HDist(pos, next) > 15.0f) MoveWorld(gameScene, next - pos, 1.0f);

	//引っかかりの確認
	botState.stuckTimer++;
	if (botState.stuckTimer >= 240)
	{
		const float moved = HDist(pos, botState.stuckPos);
		if (moved < 40.0f && HDist(pos, target) > 80.0f)
		{
			botState.stuckCount++;
			PlayBot::Log("STUCK #%d stage=%s pos=(%.0f,%.0f,%.0f) next=(%.0f,%.0f,%.0f) target=(%.0f,%.0f,%.0f) poly=%d pathLen=%d",
				botState.stuckCount, botState.stageId.c_str(), pos.x, pos.y, pos.z, next.x, next.y, next.z, target.x, target.y, target.z,
				gameScene.navMesh_.FindPolygonId(pos), static_cast<int>(botState.path.size()));
			RequestShot("stuck");
			botState.replanTimer = 0;
			if (botState.stuckCount >= 3)
			{
				Issue("bot stuck repeatedly at (%.0f,%.0f,%.0f) stage=%s -> teleported to next waypoint", pos.x, pos.y, pos.z, botState.stageId.c_str());
				Vector3 warpPos = next;
				warpPos.y = pos.y;
				player.SetPos(warpPos);
				botState.stuckCount = 0;
			}
		}
		else
		{
			botState.stuckCount = 0;
		}
		botState.stuckPos = pos;
		botState.stuckTimer = 0;
	}
}

void PlayBotAccess::AimAt(GameScene& gameScene, const Vector3& point)
{
	PlayerCamera& camera = gameScene.playerCamera_;
	const Vector3 camPos = camera.GetPos();
	const Vector3 actual = (camera.GetCameraTarget() - camPos).Normalize();
	const Vector3 desired = (point - camPos).Normalize();

	Vector3 actualFlat = actual; actualFlat.y = 0.0f;
	Vector3 desiredFlat = desired; desiredFlat.y = 0.0f;
	const float yawErr = Wrap(Character::DirToYaw(desiredFlat) - Character::DirToYaw(actualFlat));
	const float pitchErr = std::asin(std::clamp(desired.y, -1.0f, 1.0f)) - std::asin(std::clamp(actual.y, -1.0f, 1.0f));

	//上下の向きの符号がわからないので、誤差が増え続けたら反転する
	if (std::fabs(pitchErr) > 0.05f && std::fabs(pitchErr) > std::fabs(botState.lastPitchErr) * 1.02f) botState.pitchGrow++;
	else botState.pitchGrow = 0;
	if (botState.pitchGrow >= 5)
	{
		botState.pitchSign *= -1.0f;
		botState.pitchGrow = 0;
		PlayBot::Log("  aim: flip pitch sign -> %.0f", botState.pitchSign);
	}
	botState.lastPitchErr = pitchErr;

	camera.SetRotation(camera.GetYaw() + yawErr * 0.6f, camera.GetPitch() + botState.pitchSign * pitchErr * 0.6f);
}

void PlayBotAccess::Engage(GameScene& gameScene, EnemyBase& enemy)
{
	Player& player = *gameScene.pPlayer_;
	const Vector3 pos = player.GetPos();
	const float distance = HDist(pos, enemy.GetPos());
	const Pistol* gun = player.GetPistol();
	const int ammo = gun ? gun->GetAmmo() : 0;
	const int reserve = gun ? gun->GetReserveAmmo() : 0;
	const bool canSee = enemy.HasLineOfSight(enemy.GetPos(), pos);
	const float knifeRange = enemy.IsBoss() ? 260.0f : 170.0f;

	botState.targetName = enemy.GetDebugName().empty() ? (enemy.IsBoss() ? "Boss" : "enemy") : enemy.GetDebugName();
	botState.targetDist = distance;

	if (distance < knifeRange || (ammo == 0 && reserve == 0))
	{
		//近いのでナイフ(弾がなければ近づいてナイフ)
		if (distance > knifeRange * 0.7f) Navigate(gameScene, enemy.GetPos());
		else
		{
			botState.stuckTimer = 0;
			Vector3 dir = enemy.GetPos() - pos;
			MoveWorld(gameScene, dir, 0.3f);
			if (botState.attackCooldown <= 0)
			{
				Tap("attack");
				botState.attackCooldown = 12;
				botState.knifes++;
			}
		}
		return;
	}

	if (canSee && distance < 1600.0f)
	{
		botState.stuckTimer = 0;
		Hold("aim");
		Vector3 head = enemy.GetHeadPos();
		AimAt(gameScene, head);
		if (ammo == 0)
		{
			if (botState.reloadCooldown <= 0) { Tap("reload"); botState.reloadCooldown = 30; }
			return;
		}
		if (player.IsAiming() && botState.shootCooldown <= 0)
		{
			const Vector3 aimPos = player.CalcAimPoint();
			const float aimError = (aimPos - head).Length();
			if (aimError < (enemy.IsBoss() ? 80.0f : 30.0f))
			{
				Tap("attack");
				botState.shootCooldown = 14;
				botState.shots++;
			}
		}
		return;
	}

	Navigate(gameScene, enemy.GetPos());
}

void PlayBotAccess::NormalPlay(GameScene& gameScene)
{
	Player& player = *gameScene.pPlayer_;
	const Vector3 pos = player.GetPos();
	if (botState.attackCooldown > 0) botState.attackCooldown--;
	if (botState.shootCooldown > 0) botState.shootCooldown--;
	if (botState.parryCooldown > 0) botState.parryCooldown--;
	if (botState.reloadCooldown > 0) botState.reloadCooldown--;
	botState.targetName = "-";
	botState.targetDist = 0.0f;

	if (botState.god[botState.stageId] && player.GetHP() < player.GetMaxHP() && player.GetHP() > 0) player.SetHP(player.GetMaxHP());

	//チュートリアルでポーズと設定を試す
	if (botState.stageId == "Tutorial" && !botState.pauseTested && botState.normalFrames == 300)
	{
		botState.pauseTested = true;
		PlayBot::Log("PAUSE TEST start");
		botState.macro.push_back({ "pause", 40 });
		botState.macro.push_back({ "next", 30 });	//設定
		botState.macro.push_back({ "right", 10 });
		botState.macro.push_back({ "", 1 });
		botState.macro.push_back({ "right", 10 });
		botState.macro.push_back({ "down", 10 });
		botState.macro.push_back({ "left", 20 });
		botState.macro.push_back({ "back", 30 });	//メインへ(保存)
		botState.macro.push_back({ "back", 30 });	//再開
		return;
	}

	//時間切れ
	const int timeout = gameScene.scoreAttack_.IsEnabled() ? 60 * 60 * 6 : 60 * 60 * 8;
	if (botState.mode != Mode::PauseToSelect && botState.normalFrames > timeout && !botState.timeoutLogged)
	{
		botState.timeoutLogged = true;
		if (gameScene.scoreAttack_.IsEnabled())
		{
			Issue("score attack still running after 6 min (time bonuses keep extending?) -> force time up");
			gameScene.scoreAttack_.GetTimeLimit().SetRemainTime(0.0f);
		}
		else if (botState.mode == Mode::Play && gameScene.goal_.IsEnabled() && !gameScene.goal_.IsGuarded())
		{
			Issue("bot could not reach goal in 8 min stage=%s -> teleport to goal", botState.stageId.c_str());
			player.SetPos(gameScene.goal_.GetPos());
		}
		else
		{
			Issue("bot could not finish stage=%s mode=%s in time -> pause to stage select", botState.stageId.c_str(), ModeName(botState.mode));
			botState.mode = Mode::PauseToSelect;
		}
	}

	if (botState.mode == Mode::PauseToSelect)
	{
		if (!botState.pauseToSelectStarted && botState.normalFrames > 120)
		{
			botState.pauseToSelectStarted = true;
			PlayBot::Log("PAUSE -> StageSelect");
			botState.macro.push_back({ "pause", 40 });
			botState.macro.push_back({ "down", 12 });
			botState.macro.push_back({ "down", 12 });
			botState.macro.push_back({ "next", 10 });
		}
		return;
	}

	//ナビゲーターのセリフを送る
	if (gameScene.navigator_.IsTalking() && botState.normalFrames % 90 == 0 && !player.CanKick() && !player.IsGrabbed()) Tap("next");

	//わざとやられる
	if (botState.mode == Mode::Suicide)
	{
		std::shared_ptr<EnemyBase> pNearest;
		float bestDistance = 1e9f;
		for (auto& pEnemy : gameScene.enemies_)
		{
			if (pEnemy->IsDying() || pEnemy->IsHidden()) continue;
			const float distance = HDist(pos, pEnemy->GetPos());
			if (distance < bestDistance) { bestDistance = distance; pNearest = pEnemy; }
		}
		if (pNearest && bestDistance > 90.0f) Navigate(gameScene, pNearest->GetPos());
		return;
	}

	//掴まれたら振りほどく
	if (player.IsGrabbed())
	{
		if (botState.normalFrames % 3 == 0) Tap("grab");
		if (botState.normalFrames % 3 == 1) Tap("kick");
		return;
	}
	if (player.IsFinishing())
	{
		Tap("kick");
		return;
	}
	if (player.CanFinish() || player.CanKick())
	{
		Tap("kick");
		botState.kicks++;
		return;
	}

	//突きをはじく
	if (botState.parryCooldown <= 0 && player.CanParry())
	{
		for (auto& pEnemy : gameScene.enemies_)
		{
			if (pEnemy->IsDying() || pEnemy->IsHidden()) continue;
			if (HDist(pos, pEnemy->GetPos()) > 320.0f) continue;
			if (pEnemy->GetAnimationState() != Animation::AnimationState::Thrust) continue;
			if (pEnemy->GetAnimTime() < 1.0f) continue;
			Tap("parry");
			botState.parryCooldown = 60;
			botState.parries++;
			return;
		}
	}

	//狙う敵
	const bool isScore = gameScene.scoreAttack_.IsEnabled();
	const bool hasGoal = gameScene.goal_.IsEnabled();
	const bool nearGoal = hasGoal && HDist(pos, gameScene.goal_.GetPos()) < 1500.0f;
	std::shared_ptr<EnemyBase> target;
	float bestDistance = 1e9f;
	for (auto& pEnemy : gameScene.enemies_)
	{
		if (pEnemy->IsDying() || pEnemy->IsHidden()) continue;
		const float distance = HDist(pos, pEnemy->GetPos());
		bool relevant = false;
		if (pEnemy->IsBoss() || isScore) relevant = true;
		else if (distance < 350.0f) relevant = true;
		else if (pEnemy->IsAlert() && distance < 1200.0f) relevant = true;
		else if (nearGoal && gameScene.goal_.IsGuarded() && HDist(pEnemy->GetPos(), gameScene.goal_.GetPos()) < 1500.0f) relevant = true;
		if (!relevant) continue;
		if (distance < bestDistance) { bestDistance = distance; target = pEnemy; }
	}
	if (target)
	{
		Engage(gameScene, *target);
		return;
	}

	//目的地へ
	if (hasGoal)
	{
		Navigate(gameScene, gameScene.goal_.GetPos());
		return;
	}
	if (gameScene.pBoss_ && gameScene.pBoss_->IsHidden() && gameScene.stageData_.hasBossIntro)
	{
		const Cell& land = gameScene.stageData_.bossIntro.land;
		Navigate(gameScene, gameScene.pStage_->CellToWorld(land.x, land.y));
		return;
	}

	//何もないときは歩き回る
	const auto& polygons = gameScene.navMesh_.GetPolygons();
	if (!polygons.empty())
	{
		botState.wanderTimer--;
		if (!botState.hasWander || botState.wanderTimer <= 0 || HDist(pos, botState.wanderPos) < 60.0f)
		{
			botState.wanderPos = polygons[GetRand(static_cast<int>(polygons.size()) - 1)].center;
			botState.hasWander = true;
			botState.wanderTimer = 600;
		}
		Navigate(gameScene, botState.wanderPos);
	}
}
