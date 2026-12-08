#pragma once
#include "Enemy/EnemyBase.h"
#include <map>
#include <string>
#include <vector>

/// <summary>
/// マス座標(ステージ設計シートの座標。xは東、yは南に増える)
/// </summary>
struct Cell
{
	float x = 0.0f;
	float y = 0.0f;
};

/// <summary>
/// 敵1体分の配置
/// </summary>
struct EnemyPlacement
{
	std::string id;									//G1などの名前(デバッグ用)
	std::string type;								//敵の種類(EnemyParam.csvのType)
	EnemyBase::EnemyPatrolState patrolState = EnemyBase::EnemyPatrolState::Orbit;	//巡回の仕方
	Cell facing;									//最初に向く方向(東西南北の1マス分)
	std::vector<Cell> patrolCells;					//巡回ポイント(最初のポイントを初期位置にする)
	bool isGoalGuard = false;						//ゴールを守る敵か(全員倒すまでゴールできない)
	bool hasArea = false;							//持ち場があるか
	Cell areaMin;									//持ち場の北西の角のマス
	Cell areaMax;									//持ち場の南東の角のマス(このマスも含む)
};

/// <summary>
/// アイテム1つ分の配置
/// </summary>
struct ItemPlacement
{
	std::string type;		//アイテムの種類(TimeOrbなど)
	Cell cell;				//置くマス
	float value = 0.0f;		//効果の量(時間増加なら増える秒数)
};

/// <summary>
/// 投げられる物1つ分の配置
/// </summary>
struct ThrowPlacement
{
	std::string type;		//物の種類(Throw_Carなど)
	std::string dir;		//長い向き(NS:回転なし EW:90度回す)
	Cell cell;				//置くマス
};

/// <summary>
/// 範囲に入ったら出すヒント1つ分(チュートリアル用)
/// </summary>
struct HintZone
{
	Cell min;				//範囲の北西の角のマス
	Cell max;				//範囲の南東の角のマス(このマスも含む)
	std::vector<std::wstring> buttons;	//ボタン(LT+RTのように+でつなげる)
	std::vector<std::wstring> actions;	//ボタンごとの行動の名前
	std::wstring note;					//下に小さく出す補足(空なら出さない)
	std::string clear;		//ヒントを引っ込めるクリア条件(Leave/Disguise/Kill。空ならLeave)
};

/// <summary>
/// ナビゲーターのセリフ1つ分
/// </summary>
struct NaviLineData
{
	std::string trigger;		//きっかけ(Start=開始 Zone=範囲に入った それ以外はゲームの出来事の名前)
	Cell min;					//出す範囲の北西の角のマス
	Cell max;					//出す範囲の南東の角のマス(このマスも含む)
	float delay = 0.0f;			//きっかけから出すまでの時間(秒)
	std::wstring text;			//字幕(\nは改行にしてある)
	std::wstring voicePath;		//声のファイル(空なら字幕だけ)
};

/// <summary>
/// ゲームを止めて出す説明カード1枚分
/// </summary>
struct TutorialCardData
{
	Cell min;					//出す範囲の北西の角のマス
	Cell max;					//出す範囲の南東の角のマス(このマスも含む)
	std::wstring button;		//ボタン
	std::wstring action;		//行動の名前
	std::wstring text;			//説明(\nは改行にしてある)
	std::wstring moviePath;		//動画(無ければ砂嵐)
};

/// <summary>
/// タイトルの背景を映す監視カメラ1台分
/// </summary>
struct TitleCamera
{
	Cell pos;				//カメラを置くマス
	float height = 0.0f;	//床からの高さ(マス数)
	Cell look;				//首を振る中心のマス
};

/// <summary>
/// ボスの登場演出の設定
/// </summary>
struct BossIntroData
{
	float triggerY = 0.0f;			//このマスより北へ進んだら始める
	Cell land;						//ボスの着地点
	float fallHeight = 0.0f;		//落とし始める高さ
	float landShakeTime = 0.0f;		//着地の揺れの時間
	float landShakePower = 0.0f;	//着地の揺れの強さ
	float lookTime = 0.0f;			//こちらを見る時間
	Cell start;						//ボスが飛び降り始める屋上の位置
	float startHeight = 0.0f;		//屋上の高さ
	float appearTime = 0.0f;		//屋上で立っている時間
	float jumpTime = 0.0f;			//屋上から着地点までの滞空時間
	float leaveJumpTime = 0.0f;		//屋上から飛び降りるまでの時間
};

struct RubbleData
{
	//当たり判定のモデルのパス
	std::wstring collisionModelPath;

	//がれきモデルの描画パス
	std::wstring drawModelPath;

	//置くマス
	Cell cell;

	//ナビメッシュでふさぐ範囲
	//南東の角のマス
	Cell navMeshRangeMax;
	//北西の角のマス
	Cell navMeshRangeMin;
};

struct BossWallData
{
	//壊れる前の壁のモデルのパス
	std::wstring drawModelPath;

	//壊れたあとの壁のモデルのパス
	std::wstring brokenModelPath;

	//置くマス
	Cell cell;
};

/// <summary>
/// ステージ1つ分の配置データ
/// </summary>
struct StageData
{
	Cell playerStart;							//プレイヤーの初期位置
	bool hasPlayerFacing = false;				//プレイヤーの最初の向きを決めるか
	Cell playerFacing;							//プレイヤーの最初の向き(東西南北の1マス分)
	std::vector<std::wstring> hiddenMaterials;	//描画しないマテリアル(作り直す前のモデルに残った物を消す)
	std::vector<EnemyPlacement> enemies;		//敵の配置
	std::vector<ItemPlacement> items;			//アイテムの配置
	std::vector<ThrowPlacement> throwObjects;	//投げられる物の配置
	float timeLimit = 0.0f;						//制限時間。0なら制限時間なし
	float headShotTimeBonus = 0.0f;				//ヘッドショットで倒したときに増える時間
	float kickTimeBonus = 0.0f;					//蹴りで倒したときに増える時間
	float knifeTimeBonus = 0.0f;				//ナイフで倒したときに増える時間
	float comboTimeBonus = 0.0f;				//コンボが5の倍数になったときに増える時間
	float spawnSafeCells = 0.0f;				//プレイヤーからこのマス数以内の湧き地点は使わない
	int rankS = 0;								//Sランクになるスコア
	int rankA = 0;								//Aランクになるスコア
	int rankB = 0;								//Bランクになるスコア
	Cell goal;									//ゴールの位置(ステルスのみ)
	float goalRadius = 0.0f;					//ゴールに着いたことにする距離(マス数)
	bool hasGoal = false;						//ゴールのあるステージかどうか
	bool hasNoDisguiseArea = false;				//変装できないエリアがあるステージかどうか
	Cell noDisguiseMin;							//変装できないエリアの北西の角のマス
	Cell noDisguiseMax;							//変装できないエリアの南東の角のマス(このマスも含む)
	std::vector<HintZone> hints;				//範囲に入ったら出すヒント(無いステージは空)
	std::vector<TitleCamera> titleCameras;		//タイトルの監視カメラ(無いステージは空)
	std::vector<NaviLineData> naviLines;		//ナビゲーターのセリフ(無いステージは空)
	std::vector<TutorialCardData> cards;		//説明カード(無いステージは空)
	bool hasParryTutorial = false;				//初めての突きでパリィを教えるか
	bool hasFightTutorial = false;				//初めて敵が迫ったときと蹴れるときに戦い方を教えるか
	bool hasFog = false;						//フォグをかけるステージかどうか
	bool hasBossIntro = false;					//ボスの登場演出があるステージかどうか
	bool hasRubble = false;						//瓦礫があるステージかどうか
	bool hasCollapse = false;					//崩れるオブジェクトがあるステージかどうか
	BossIntroData bossIntro;					//ボスの登場演出の設定
	BossIntroData collapse;						//崩れるオブジェクトの設定
	RubbleData rubble;							//瓦礫の設定
	bool hasBossWall = false;					//ボスが壊す壁があるステージかどうか
	BossWallData bossWall;						//ボスが壊す壁の設定
	bool isEnemyDebugIdle = false;				//敵を最初から待機させるかどうか(デバッグ用)
	float fogStartCells = 0.0f;					//霞み始める距離(マス数)
	float fogEndCells = 0.0f;					//完全に霞む距離(マス数)
	int fogColorR = 0;							//フォグと空(背景)の色
	int fogColorG = 0;
	int fogColorB = 0;
};

/// <summary>
/// ステージ一覧の1つ分(data/CSV/StageList.csvの1行分)
/// </summary>
struct StageInfo
{
	std::string id;				//ステージの名前(セーブデータなどで使う)
	std::wstring name;			//画面に出す名前
	std::wstring collisionModelPath;	//当たり判定用のモデル(ナビメッシュと目印も持つ)
	std::wstring drawModelPath;		//描画用のモデル(空なら当たり判定用のモデルを描画する)
	std::wstring paramPath;		//ステージの設定のCSV
	std::wstring enemyPath;		//敵の配置のCSV
	std::wstring itemPath;		//アイテムの配置のCSV(置かないステージは空)
	std::wstring spawnPath;		//敵の湧き方のCSV(湧かないステージは空)
	std::wstring throwPath;		//投げられる物の配置のCSV(置かないステージは空)
	std::string nextStageId;	//ゴールのムービーのあとに切り替えるステージのId(無ければ空。ムービーも流さずにクリア)
	bool isSelectable = true;	//ステージセレクトに出すか
	std::wstring description;	//ステージセレクトの説明(\nで改行)
	std::wstring thumbPath;		//ステージセレクトの写真(無ければ空)
};

/// <summary>
/// ステージ一覧をCSVから読み込む
/// </summary>
/// <param name="path">ステージ一覧のCSV(1行に1ステージ、並べたい順)</param>
std::vector<StageInfo> LoadStageList(const std::wstring& path);

/// <summary>
/// ステージの配置データをCSVから読み込む
/// </summary>
/// <param name="stage">読み込むステージ</param>
StageData LoadStageData(const StageInfo& stage);
