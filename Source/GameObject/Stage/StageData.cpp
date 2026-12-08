#include "StageData.h"
#include "CSV.h"
#include <cassert>

namespace
{
	//巡回ポイントの最大数(CSVのX1,Y1～X4,Y4)
	constexpr int kMaxPatrolPoints = 4;

	/// <summary>
	/// 巡回の仕方の文字列を変換する
	/// </summary>
	EnemyBase::EnemyPatrolState ToPatrolState(const std::string& name)
	{
		if (name == "Orbit") return EnemyBase::EnemyPatrolState::Orbit;
		if (name == "Return") return EnemyBase::EnemyPatrolState::Return;

		//書き間違いに気付けるよう止める
		assert(false && "PatrolStateはOrbitかReturnで書いてください");
		return EnemyBase::EnemyPatrolState::Orbit;
	}

	/// <summary>
	/// 向きの文字列を1マス分の向きに変換する
	/// </summary>
	Cell ToFacing(const std::string& name)
	{
		if (name == "East") return { 1.0f, 0.0f };
		if (name == "West") return { -1.0f, 0.0f };
		if (name == "South") return { 0.0f, 1.0f };
		if (name == "North") return { 0.0f, -1.0f };

		//書き間違いに気付けるよう止める
		assert(false && "FacingはEast/West/South/Northで書いてください");
		return { 1.0f, 0.0f };
	}

	/// <summary>
	/// 敵の配置のCSVを読み込む
	/// </summary>
	std::vector<EnemyPlacement> LoadEnemyPlacements(const std::wstring& path)
	{
		const CSV::Table csv = CSV::Read(path);

		std::vector<EnemyPlacement> placements;
		if (csv.empty()) return placements;

		//列名から列番号を一度だけ調べておく
		const int idCol = CSV::FindColumn(csv, "Id");
		const int typeCol = CSV::FindColumn(csv, "Type");
		const int patrolStateCol = CSV::FindColumn(csv, "PatrolState");
		const int facingCol = CSV::FindColumn(csv, "Facing");
		assert(idCol != -1 && typeCol != -1 && patrolStateCol != -1 && facingCol != -1 && "敵の配置のCSVに列がありません");

		//ゴールを守る敵の列は任意(1なら守る)
		const int goalGuardCol = CSV::FindColumn(csv, "GoalGuard");

		//持ち場の列は任意(空なら持ち場なし)
		const int areaMinXCol = CSV::FindColumn(csv, "AreaMinX");
		const int areaMinYCol = CSV::FindColumn(csv, "AreaMinY");
		const int areaMaxXCol = CSV::FindColumn(csv, "AreaMaxX");
		const int areaMaxYCol = CSV::FindColumn(csv, "AreaMaxY");

		//巡回ポイントの列(X1,Y1～X4,Y4)
		int xCols[kMaxPatrolPoints] = {};
		int yCols[kMaxPatrolPoints] = {};
		for (int point = 0; point < kMaxPatrolPoints; ++point)
		{
			xCols[point] = CSV::FindColumn(csv, "X" + std::to_string(point + 1));
			yCols[point] = CSV::FindColumn(csv, "Y" + std::to_string(point + 1));
		}

		//2行目からが敵1体ずつのデータ
		for (size_t i = 1; i < csv.size(); ++i)
		{
			const CSV::Row& row = csv[i];

			EnemyPlacement placement;
			placement.id = CSV::GetCell(row, idCol);
			placement.type = CSV::GetCell(row, typeCol);
			placement.patrolState = ToPatrolState(CSV::GetCell(row, patrolStateCol));
			placement.facing = ToFacing(CSV::GetCell(row, facingCol));
			placement.isGoalGuard = (CSV::GetCell(row, goalGuardCol) == "1");

			//持ち場
			const std::string& areaMinX = CSV::GetCell(row, areaMinXCol);
			if (!areaMinX.empty())
			{
				placement.hasArea = true;
				placement.areaMin = { CSV::ToFloat(areaMinX), CSV::ToFloat(CSV::GetCell(row, areaMinYCol)) };
				placement.areaMax = { CSV::ToFloat(CSV::GetCell(row, areaMaxXCol)), CSV::ToFloat(CSV::GetCell(row, areaMaxYCol)) };
			}

			//巡回ポイントは左から読み、空のセルが出たら終わり
			for (int point = 0; point < kMaxPatrolPoints; ++point)
			{
				const std::string& x = CSV::GetCell(row, xCols[point]);
				const std::string& y = CSV::GetCell(row, yCols[point]);
				if (x.empty() || y.empty()) break;

				placement.patrolCells.push_back({ CSV::ToFloat(x), CSV::ToFloat(y) });
			}

			//最初の巡回ポイントを初期位置にするので、1つは必要
			assert(!placement.patrolCells.empty() && "敵の巡回ポイントが1つもありません");
			if (placement.patrolCells.empty()) continue;

			placements.push_back(placement);
		}

		return placements;
	}

	/// <summary>
	/// CSVでは改行を\nと書くので、本当の改行にする
	/// </summary>
	std::wstring ToMultiLine(const std::wstring& text)
	{
		std::wstring result;
		for (size_t i = 0; i < text.size(); ++i)
		{
			if (text[i] == L'\\' && i + 1 < text.size() && text[i + 1] == L'n')
			{
				result += L'\n';
				++i;
				continue;
			}
			result += text[i];
		}
		return result;
	}

	/// <summary>
	/// 範囲に入ったら出すヒントのCSVを読み込む
	/// </summary>
	std::vector<HintZone> LoadHintZones(const std::wstring& path)
	{
		const CSV::Table csv = CSV::Read(path);

		std::vector<HintZone> hints;
		if (csv.empty()) return hints;

		const int minXCol = CSV::FindColumn(csv, "MinX");
		const int minYCol = CSV::FindColumn(csv, "MinY");
		const int maxXCol = CSV::FindColumn(csv, "MaxX");
		const int maxYCol = CSV::FindColumn(csv, "MaxY");
		const int buttonCol = CSV::FindColumn(csv, "Button");
		const int actionCol = CSV::FindColumn(csv, "Action");

		//補足とクリア条件の列は任意(クリア条件が空なら範囲から出たら引っ込む)
		const int noteCol = CSV::FindColumn(csv, "Note");
		const int clearCol = CSV::FindColumn(csv, "Clear");
		assert(minXCol != -1 && minYCol != -1 && maxXCol != -1 && maxYCol != -1 && buttonCol != -1 && actionCol != -1 && "ヒントのCSVに列がありません");

		//スラッシュで区切った並びに分ける
		auto split = [](const std::wstring& text)
			{
				std::vector<std::wstring> parts;
				size_t start = 0;
				while (true)
				{
					const size_t end = text.find(L'/', start);
					parts.push_back(text.substr(start, end - start));
					if (end == std::wstring::npos) break;
					start = end + 1;
				}
				return parts;
			};

		for (size_t i = 1; i < csv.size(); ++i)
		{
			const CSV::Row& row = csv[i];

			HintZone hint;
			hint.min = { CSV::ToFloat(CSV::GetCell(row, minXCol)), CSV::ToFloat(CSV::GetCell(row, minYCol)) };
			hint.max = { CSV::ToFloat(CSV::GetCell(row, maxXCol)), CSV::ToFloat(CSV::GetCell(row, maxYCol)) };

			hint.buttons = split(CSV::ToWString(CSV::GetCell(row, buttonCol)));
			hint.actions = split(CSV::ToWString(CSV::GetCell(row, actionCol)));
			hint.note = CSV::ToWString(CSV::GetCell(row, noteCol));
			hint.clear = CSV::GetCell(row, clearCol);

			hints.push_back(hint);
		}

		return hints;
	}

	/// <summary>
	/// ナビゲーターのセリフのCSVを読み込む
	/// </summary>
	std::vector<NaviLineData> LoadNaviLines(const std::wstring& path)
	{
		const CSV::Table csv = CSV::Read(path);

		std::vector<NaviLineData> lines;
		if (csv.empty()) return lines;

		const int triggerCol = CSV::FindColumn(csv, "Trigger");
		const int minXCol = CSV::FindColumn(csv, "MinX");
		const int minYCol = CSV::FindColumn(csv, "MinY");
		const int maxXCol = CSV::FindColumn(csv, "MaxX");
		const int maxYCol = CSV::FindColumn(csv, "MaxY");
		const int delayCol = CSV::FindColumn(csv, "Delay");
		const int textCol = CSV::FindColumn(csv, "Text");
		const int pathCol = CSV::FindColumn(csv, "Path");
		assert(triggerCol != -1 && minXCol != -1 && minYCol != -1 && maxXCol != -1 && maxYCol != -1 &&
			delayCol != -1 && textCol != -1 && pathCol != -1 && "ナビゲーターのCSVに列がありません");

		for (size_t i = 1; i < csv.size(); ++i)
		{
			const CSV::Row& row = csv[i];

			NaviLineData line;
			line.trigger = CSV::GetCell(row, triggerCol);
			//範囲はZone以外(Start/Parry/Seen)では空なので、空なら0にする
			auto toFloatOrZero = [&row](int col)
				{
					const std::string& cell = CSV::GetCell(row, col);
					return cell.empty() ? 0.0f : CSV::ToFloat(cell);
				};
			line.min = { toFloatOrZero(minXCol), toFloatOrZero(minYCol) };
			line.max = { toFloatOrZero(maxXCol), toFloatOrZero(maxYCol) };
			line.delay = CSV::ToFloat(CSV::GetCell(row, delayCol));
			line.text = ToMultiLine(CSV::ToWString(CSV::GetCell(row, textCol)));
			line.voicePath = CSV::ToWString(CSV::GetCell(row, pathCol));
			lines.push_back(line);
		}

		return lines;
	}

	/// <summary>
	/// 説明カードのCSVを読み込む
	/// </summary>
	std::vector<TutorialCardData> LoadTutorialCards(const std::wstring& path)
	{
		const CSV::Table csv = CSV::Read(path);

		std::vector<TutorialCardData> cards;
		if (csv.empty()) return cards;

		const int minXCol = CSV::FindColumn(csv, "MinX");
		const int minYCol = CSV::FindColumn(csv, "MinY");
		const int maxXCol = CSV::FindColumn(csv, "MaxX");
		const int maxYCol = CSV::FindColumn(csv, "MaxY");
		const int buttonCol = CSV::FindColumn(csv, "Button");
		const int actionCol = CSV::FindColumn(csv, "Action");
		const int textCol = CSV::FindColumn(csv, "Text");
		const int movieCol = CSV::FindColumn(csv, "Movie");
		assert(minXCol != -1 && minYCol != -1 && maxXCol != -1 && maxYCol != -1 &&
			buttonCol != -1 && actionCol != -1 && textCol != -1 && movieCol != -1 && "説明カードのCSVに列がありません");

		for (size_t i = 1; i < csv.size(); ++i)
		{
			const CSV::Row& row = csv[i];

			TutorialCardData card;
			card.min = { CSV::ToFloat(CSV::GetCell(row, minXCol)), CSV::ToFloat(CSV::GetCell(row, minYCol)) };
			card.max = { CSV::ToFloat(CSV::GetCell(row, maxXCol)), CSV::ToFloat(CSV::GetCell(row, maxYCol)) };
			card.button = CSV::ToWString(CSV::GetCell(row, buttonCol));
			card.action = CSV::ToWString(CSV::GetCell(row, actionCol));
			card.text = ToMultiLine(CSV::ToWString(CSV::GetCell(row, textCol)));
			card.moviePath = CSV::ToWString(CSV::GetCell(row, movieCol));
			cards.push_back(card);
		}

		return cards;
	}

	/// <summary>
	/// タイトルの監視カメラのCSVを読み込む
	/// </summary>
	std::vector<TitleCamera> LoadTitleCameras(const std::wstring& path)
	{
		const CSV::Table csv = CSV::Read(path);

		std::vector<TitleCamera> cameras;
		if (csv.empty()) return cameras;

		const int xCol = CSV::FindColumn(csv, "X");
		const int yCol = CSV::FindColumn(csv, "Y");
		const int heightCol = CSV::FindColumn(csv, "Height");
		const int lookXCol = CSV::FindColumn(csv, "LookX");
		const int lookYCol = CSV::FindColumn(csv, "LookY");
		assert(xCol != -1 && yCol != -1 && heightCol != -1 && lookXCol != -1 && lookYCol != -1 && "タイトルの監視カメラのCSVに列がありません");

		for (size_t i = 1; i < csv.size(); ++i)
		{
			const CSV::Row& row = csv[i];

			TitleCamera camera;
			camera.pos = { CSV::ToFloat(CSV::GetCell(row, xCol)), CSV::ToFloat(CSV::GetCell(row, yCol)) };
			camera.height = CSV::ToFloat(CSV::GetCell(row, heightCol));
			camera.look = { CSV::ToFloat(CSV::GetCell(row, lookXCol)), CSV::ToFloat(CSV::GetCell(row, lookYCol)) };
			cameras.push_back(camera);
		}

		return cameras;
	}

	/// <summary>
	/// アイテムの配置のCSVを読み込む
	/// </summary>
	std::vector<ItemPlacement> LoadItemPlacements(const std::wstring& path)
	{
		const CSV::Table csv = CSV::Read(path);

		std::vector<ItemPlacement> placements;
		if (csv.empty()) return placements;

		//列名から列番号を一度だけ調べておく
		const int typeCol = CSV::FindColumn(csv, "Type");
		const int xCol = CSV::FindColumn(csv, "X");
		const int yCol = CSV::FindColumn(csv, "Y");
		const int valueCol = CSV::FindColumn(csv, "Value");
		assert(typeCol != -1 && xCol != -1 && yCol != -1 && valueCol != -1 && "アイテムの配置のCSVに列がありません");

		//2行目からがアイテム1つずつのデータ
		for (size_t i = 1; i < csv.size(); ++i)
		{
			const CSV::Row& row = csv[i];

			ItemPlacement placement;
			placement.type = CSV::GetCell(row, typeCol);
			placement.cell.x = CSV::ToFloat(CSV::GetCell(row, xCol));
			placement.cell.y = CSV::ToFloat(CSV::GetCell(row, yCol));
			placement.value = CSV::ToFloat(CSV::GetCell(row, valueCol));
			placements.push_back(placement);
		}

		return placements;
	}

	/// <summary>
	/// 投げられる物の配置のCSVを読み込む
	/// </summary>
	std::vector<ThrowPlacement> LoadThrowPlacements(const std::wstring& path)
	{
		const CSV::Table csv = CSV::Read(path);

		std::vector<ThrowPlacement> placements;
		if (csv.empty()) return placements;

		//列名から列番号を一度だけ調べる
		const int typeCol = CSV::FindColumn(csv, "Type");
		const int dirCol = CSV::FindColumn(csv, "Dir");
		const int xCol = CSV::FindColumn(csv, "X");
		const int yCol = CSV::FindColumn(csv, "Y");
		assert(typeCol != -1 && dirCol != -1 && xCol != -1 && yCol != -1 && "投げられる物の配置のCSVに列がありません");

		//2行目からが物1つずつのデータ
		for (size_t i = 1; i < csv.size(); ++i)
		{
			const CSV::Row& row = csv[i];

			ThrowPlacement placement;
			placement.type = CSV::GetCell(row, typeCol);
			placement.dir = CSV::GetCell(row, dirCol);
			placement.cell.x = CSV::ToFloat(CSV::GetCell(row, xCol));
			placement.cell.y = CSV::ToFloat(CSV::GetCell(row, yCol));
			placements.push_back(placement);
		}

		return placements;
	}
}

std::vector<StageInfo> LoadStageList(const std::wstring& path)
{
	const CSV::Table csv = CSV::Read(path);

	std::vector<StageInfo> stages;
	if (csv.empty()) return stages;

	//列名から列番号を一度だけ調べる
	const int idCol = CSV::FindColumn(csv, "Id");
	const int nameCol = CSV::FindColumn(csv, "Name");
	const int collisionModelCol = CSV::FindColumn(csv, "CollisionModel");
	const int drawModelCol = CSV::FindColumn(csv, "DrawModel");
	const int paramCol = CSV::FindColumn(csv, "Param");
	const int enemyCol = CSV::FindColumn(csv, "Enemy");
	const int itemCol = CSV::FindColumn(csv, "Item");
	const int spawnCol = CSV::FindColumn(csv, "Spawn");
	assert(idCol != -1 && nameCol != -1 && collisionModelCol != -1 && drawModelCol != -1 && paramCol != -1 && enemyCol != -1 &&
		itemCol != -1 && spawnCol != -1 && "ステージ一覧のCSVに列がありません");

	//次のステージの列は任意
	const int nextCol = CSV::FindColumn(csv, "Next");

	//投げられる物の列は任意
	const int throwCol = CSV::FindColumn(csv, "Throwable");

	//ステージセレクト用の列は任意
	const int selectCol = CSV::FindColumn(csv, "Select");
	const int descCol = CSV::FindColumn(csv, "Desc");
	const int thumbCol = CSV::FindColumn(csv, "Thumb");

	//2行目からが1ステージずつのデータ
	for (size_t i = 1; i < csv.size(); ++i)
	{
		const CSV::Row& row = csv[i];

		StageInfo stage;
		stage.id = CSV::GetCell(row, idCol);
		stage.name = CSV::ToWString(CSV::GetCell(row, nameCol));
		stage.collisionModelPath = CSV::ToWString(CSV::GetCell(row, collisionModelCol));
		stage.drawModelPath = CSV::ToWString(CSV::GetCell(row, drawModelCol));
		stage.paramPath = CSV::ToWString(CSV::GetCell(row, paramCol));
		stage.enemyPath = CSV::ToWString(CSV::GetCell(row, enemyCol));
		stage.itemPath = CSV::ToWString(CSV::GetCell(row, itemCol));
		stage.spawnPath = CSV::ToWString(CSV::GetCell(row, spawnCol));
		stage.throwPath = CSV::ToWString(CSV::GetCell(row, throwCol));
		stage.nextStageId = CSV::GetCell(row, nextCol);
		stage.isSelectable = (CSV::GetCell(row, selectCol) != "0");
		stage.description = CSV::ToWString(CSV::GetCell(row, descCol));
		stage.thumbPath = CSV::ToWString(CSV::GetCell(row, thumbCol));

		//モデルと設定と敵の配置はどのステージにも必要
		assert(!stage.collisionModelPath.empty() && !stage.paramPath.empty() && !stage.enemyPath.empty() &&
			"ステージ一覧にファイルが書かれていません");

		stages.push_back(stage);
	}

	return stages;
}

StageData LoadStageData(const StageInfo& stage)
{
	StageData data;

	//ステージの設定
	const CSV::Table param = CSV::Read(stage.paramPath);
	data.playerStart.x = CSV::GetFloat(param, "PlayerStartX");
	data.playerStart.y = CSV::GetFloat(param, "PlayerStartY");

	//最初の向きは決めたいステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "PlayerFacing"))
	{
		data.hasPlayerFacing = true;
		data.playerFacing = ToFacing(CSV::GetCell(*pRow, 1));
	}

	//描画しないマテリアルは/で区切って書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "HideMaterial"))
	{
		const std::wstring names = CSV::ToWString(CSV::GetCell(*pRow, 1));
		size_t start = 0;
		while (start <= names.size())
		{
			const size_t end = names.find(L'/', start);
			const std::wstring name = names.substr(start, end - start);
			if (!name.empty()) data.hiddenMaterials.push_back(name);
			if (end == std::wstring::npos) break;
			start = end + 1;
		}
	}

	//制限時間はあるステージだけ書く(ステルスのステージには書かない)
	if (const CSV::Row* pRow = CSV::FindRow(param, "TimeLimit"))
	{
		data.timeLimit = CSV::ToFloat(CSV::GetCell(*pRow, 1));
	}

	//倒し方で増える時間も、制限時間のあるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "HeadShotTimeBonus")) data.headShotTimeBonus = CSV::ToFloat(CSV::GetCell(*pRow, 1));
	if (const CSV::Row* pRow = CSV::FindRow(param, "KickTimeBonus")) data.kickTimeBonus = CSV::ToFloat(CSV::GetCell(*pRow, 1));
	if (const CSV::Row* pRow = CSV::FindRow(param, "KnifeTimeBonus")) data.knifeTimeBonus = CSV::ToFloat(CSV::GetCell(*pRow, 1));
	if (const CSV::Row* pRow = CSV::FindRow(param, "ComboTimeBonus")) data.comboTimeBonus = CSV::ToFloat(CSV::GetCell(*pRow, 1));

	//湧き地点の設定も、敵が湧くステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "SpawnSafeCells"))
	{
		data.spawnSafeCells = CSV::ToFloat(CSV::GetCell(*pRow, 1));
	}

	//ゴールはあるステージだけ書く(スコアアタックには書かない)
	if (const CSV::Row* pRow = CSV::FindRow(param, "GoalX"))
	{
		data.hasGoal = true;
		data.goal.x = CSV::ToFloat(CSV::GetCell(*pRow, 1));
		data.goal.y = CSV::GetFloat(param, "GoalY");
		data.goalRadius = CSV::GetFloat(param, "GoalRadius");
	}

	//変装できないエリアはあるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "NoDisguiseMinX"))
	{
		data.hasNoDisguiseArea = true;
		data.noDisguiseMin.x = CSV::ToFloat(CSV::GetCell(*pRow, 1));
		data.noDisguiseMin.y = CSV::GetFloat(param, "NoDisguiseMinY");
		data.noDisguiseMax.x = CSV::GetFloat(param, "NoDisguiseMaxX");
		data.noDisguiseMax.y = CSV::GetFloat(param, "NoDisguiseMaxY");
	}

	//範囲に入ったら出すヒントはあるステージだけ書く(チュートリアル)
	if (const CSV::Row* pRow = CSV::FindRow(param, "HintFile"))
	{
		data.hints = LoadHintZones(CSV::ToWString(CSV::GetCell(*pRow, 1)));
	}

	//ナビゲーターのセリフはあるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "NaviFile"))
	{
		data.naviLines = LoadNaviLines(CSV::ToWString(CSV::GetCell(*pRow, 1)));
	}

	//説明カードはあるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "CardFile"))
	{
		data.cards = LoadTutorialCards(CSV::ToWString(CSV::GetCell(*pRow, 1)));
	}

	//初めての突きでパリィを教えるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "ParryTutorial"))
	{
		data.hasParryTutorial = CSV::ToFloat(CSV::GetCell(*pRow, 1)) != 0.0f;
	}

	//戦い方を教えるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "FightTutorial"))
	{
		data.hasFightTutorial = CSV::ToFloat(CSV::GetCell(*pRow, 1)) != 0.0f;
	}

	//タイトルの監視カメラはあるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "TitleCameraFile"))
	{
		data.titleCameras = LoadTitleCameras(CSV::ToWString(CSV::GetCell(*pRow, 1)));
	}

	//瓦礫はあるステージだけ書く
	if(const CSV::Row* pRow = CSV::FindRow(param, "RubbleColModel"))
	{
		//瓦礫の描画モデル
		const CSV::Row* pDrawRow = CSV::FindRow(param, "RubbleModel");

		data.hasRubble = true;
		data.rubble.collisionModelPath = CSV::ToWString(CSV::GetCell(*pRow, 1));
		data.rubble.drawModelPath = CSV::ToWString(CSV::GetCell(*pDrawRow, 1));
		data.rubble.cell.x = CSV::GetFloat(param, "RubbleX");
		data.rubble.cell.y = CSV::GetFloat(param, "RubbleY");
		data.rubble.navMeshRangeMax.x = CSV::GetFloat(param, "RubbleNavBlockMaxX");
		data.rubble.navMeshRangeMax.y = CSV::GetFloat(param, "RubbleNavBlockMaxY");
		data.rubble.navMeshRangeMin.x = CSV::GetFloat(param, "RubbleNavBlockMinX");
		data.rubble.navMeshRangeMin.y = CSV::GetFloat(param, "RubbleNavBlockMinY");

		//ステージが読み込めない場合に備えて、NavMeshの範囲を0にしておく
		if (data.rubble.navMeshRangeMax.x < data.rubble.navMeshRangeMin.x)
		{
			data.rubble.navMeshRangeMax.x = data.rubble.navMeshRangeMin.x;
		}
	}

	//敵を最初から待機させる(カメラ検証用のステージだけ書く)
	if (const CSV::Row* pRow = CSV::FindRow(param, "EnemyDebugIdle"))
	{
		data.isEnemyDebugIdle = CSV::ToFloat(CSV::GetCell(*pRow, 1)) != 0.0f;
	}

	//フォグはかけるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "FogStart"))
	{
		data.hasFog = true;
		data.fogStartCells = CSV::ToFloat(CSV::GetCell(*pRow, 1));
		data.fogEndCells = CSV::GetFloat(param, "FogEnd");
		data.fogColorR = static_cast<int>(CSV::GetFloat(param, "FogColorR"));
		data.fogColorG = static_cast<int>(CSV::GetFloat(param, "FogColorG"));
		data.fogColorB = static_cast<int>(CSV::GetFloat(param, "FogColorB"));
	}

	//ボスの登場演出はあるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "IntroTriggerY"))
	{
		data.hasBossIntro = true;
		data.bossIntro.triggerY = CSV::ToFloat(CSV::GetCell(*pRow, 1));
		data.bossIntro.landShakePower = CSV::GetFloat(param, "IntroLandShakePower");
		data.bossIntro.landShakeTime = CSV::GetFloat(param, "IntroLandShakeTime");
		data.bossIntro.lookTime = CSV::GetFloat(param, "IntroLookTime");
		data.bossIntro.land.x = CSV::GetFloat(param, "IntroLandX");
		data.bossIntro.land.y = CSV::GetFloat(param, "IntroLandY");
		data.bossIntro.fallHeight = CSV::GetFloat(param, "IntroFallHeight");
		data.bossIntro.start.x = CSV::GetFloat(param, "IntroStartX");
		data.bossIntro.start.y = CSV::GetFloat(param, "IntroStartY");
		data.bossIntro.startHeight = CSV::GetFloat(param, "IntroStartHeight");
		data.bossIntro.jumpTime = CSV::GetFloat(param, "IntroJumpTime");
		data.bossIntro.appearTime = CSV::GetFloat(param, "IntroAppearTime");
	}

	//崩れるオブジェクトはあるステージだけ書く
	if (CSV::FindRow(param, "CollapseLandX"))
	{
		data.hasCollapse = true;
		data.collapse.landShakePower = CSV::GetFloat(param, "CollapseLandShakePower");
		data.collapse.landShakeTime = CSV::GetFloat(param, "CollapseLandShakeTime");
		data.collapse.lookTime = CSV::GetFloat(param, "CollapseLookTime");
		data.collapse.land.x = CSV::GetFloat(param, "CollapseLandX");
		data.collapse.land.y = CSV::GetFloat(param, "CollapseLandY");
		data.collapse.fallHeight = CSV::GetFloat(param, "CollapseFallHeight");
		data.collapse.start.x = CSV::GetFloat(param, "CollapseStartX");
		data.collapse.start.y = CSV::GetFloat(param, "CollapseStartY");
		data.collapse.startHeight = CSV::GetFloat(param, "CollapseStartHeight");
		data.collapse.jumpTime = CSV::GetFloat(param, "CollapseJumpTime");
		data.collapse.leaveJumpTime = CSV::GetFloat(param, "CollapseLeaveJumpTime");
		data.collapse.appearTime = CSV::GetFloat(param, "CollapseAppearTime");
	}

	//ボスが壊す壁はあるステージだけ書く
	if (const CSV::Row* pRow = CSV::FindRow(param, "BossWallModel"))
	{
		const CSV::Row* pBrokenRow = CSV::FindRow(param, "BossWallBrokenModel");

		data.hasBossWall = true;
		data.bossWall.drawModelPath = CSV::ToWString(CSV::GetCell(*pRow, 1));
		data.bossWall.brokenModelPath = CSV::ToWString(CSV::GetCell(*pBrokenRow, 1));
		data.bossWall.cell.x = CSV::GetFloat(param, "BossWallX");
		data.bossWall.cell.y = CSV::GetFloat(param, "BossWallY");
	}

	//ランクの境目
	if (const CSV::Row* pRow = CSV::FindRow(param, "RankS"))
	{
		data.rankS = static_cast<int>(CSV::ToFloat(CSV::GetCell(*pRow, 1)));
	}
	if (const CSV::Row* pRow = CSV::FindRow(param, "RankA"))
	{
		data.rankA = static_cast<int>(CSV::ToFloat(CSV::GetCell(*pRow, 1)));
	}
	if (const CSV::Row* pRow = CSV::FindRow(param, "RankB"))
	{
		data.rankB = static_cast<int>(CSV::ToFloat(CSV::GetCell(*pRow, 1)));
	}

	//敵の配置
	data.enemies = LoadEnemyPlacements(stage.enemyPath);

	//アイテムは置くステージだけ
	if (!stage.itemPath.empty())
	{
		data.items = LoadItemPlacements(stage.itemPath);
	}

	//投げられる物は置くステージだけ
	if (!stage.throwPath.empty())
	{
		data.throwObjects = LoadThrowPlacements(stage.throwPath);
	}

	return data;
}
