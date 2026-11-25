#include "CollapseEvent.h"
#include "BossIntroEvent.h"
#include "Stage/Stage.h"
#include "Stage/Rubble.h"
#include "Stage/BossWall.h"
#include "Enemy/Oppressor.h"
#include "Player/Player.h"
#include "Physics.h"
#include "NavMesh.h"
#include "EffectManager.h"
#include <algorithm>

namespace
{
	//がれきの範囲からプレイヤーを押し出す距離
	constexpr float kRubblePushMargin = 30.0f;
}

CollapseEvent::CollapseEvent() = default;
CollapseEvent::~CollapseEvent() = default;

void CollapseEvent::Init(const StageData& stageData, const Stage& stage,
	const std::unordered_map<std::string, EnemyParam>& enemyParams, Physics& physics)
{
	//演出の設定とボスの着地点
	introData_ = stageData.collapse;
	landPos_ = stage.CellToWorld(stageData.collapse.land.x, stageData.collapse.land.y);

	//がれきがあるステージなら作成
	if (stageData.hasRubble)
	{
		//がれきでふさぐ範囲をワールド座標にする
		stage.CellRectToWorld(stageData.rubble.navMeshRangeMin, stageData.rubble.navMeshRangeMax, rubbleAreaMin_, rubbleAreaMax_);

		//瓦礫を作成
		pRubble_ = std::make_shared<Rubble>();

		//瓦礫のモデルのパスを渡す
		pRubble_->SetModelPaths(stageData.rubble.collisionModelPath, stageData.rubble.drawModelPath);
		pRubble_->SetPos(stage.CellToWorld(stageData.rubble.cell.x, stageData.rubble.cell.y));
		pRubble_->Init();

		//当たり判定に登録
		physics.Entry(pRubble_);
	}

	//ボスが壊す壁があるステージなら作成
	if (stageData.hasBossWall)
	{
		pBossWall_ = std::make_unique<BossWall>();
		pBossWall_->Init(stageData.bossWall, stage.CellToWorld(stageData.bossWall.cell.x, stageData.bossWall.cell.y));
	}

	//壁を壊す演出用のボス
	if (stageData.hasCollapse)
	{
		//壁を壊す演出用のボスを作成
		pOppressor_ = std::make_shared<Oppressor>();

		//ボスのパラメータを渡す
		pOppressor_->SetParam(enemyParams.at("Oppressor"));
		pOppressor_->SetPos(stage.CellToWorld(stageData.collapse.start.x, stageData.collapse.start.y) + Vector3(0.0f, stageData.collapse.startHeight, 0.0f));
		pOppressor_->Init();

		//演出が始まるまで穴の奥に隠しておく
		pOppressor_->SetHidden(true);
	}
}

void CollapseEvent::Update()
{
	//前のフレームの結果を消す
	isTriggered_ = false;

	if (!pRubble_ || !pOppressor_)return;

	//崩す演出がもう始まっていたら何もしない
	if (isStarted_) return;

	//がれきに触れていない場合は何もしない
	if (!pRubble_->IsTriggered())return;

	isStarted_ = true;
	isTriggered_ = true;
}

void CollapseEvent::UpdateEvent(const BossIntroEvent& introEvent, NavMesh& navMesh, Player& player)
{
	//ボスが飛び出した瞬間に壁を壊す
	if (isStarted_ && pBossWall_ && !pBossWall_->IsBroken() && introEvent.HasJumped())
	{
		pBossWall_->Break();
	}

	//ボスが着地した瞬間にがれきを出す
	if (isStarted_ && pRubble_ && !isRubblePlaced_ && introEvent.HasLanded())
	{
		PlaceRubble(navMesh, player);
	}
}

void CollapseEvent::Draw() const
{
	//がれきの描画
	if (pRubble_)pRubble_->Draw();

	//ボスが壊す壁の描画
	if (pBossWall_)pBossWall_->Draw();

	//壁を壊す演出用のボスの描画
	if (pOppressor_)pOppressor_->Draw();
}

void CollapseEvent::DrawShadow() const
{
	if (pOppressor_)pOppressor_->DrawShadow();
}

void CollapseEvent::PlaceRubble(NavMesh& navMesh, Player& player)
{
	//がれきを実体にしてナビメッシュをふさぐ
	isRubblePlaced_ = true;
	pRubble_->CreateRubble();
	navMesh.BlockArea(rubbleAreaMin_, rubbleAreaMax_);
	EffectManager::GetInstance().Play(EffectManager::EffectType::RubbleDust, pRubble_->GetPos());

	//プレイヤーが範囲内にいたらいちばん近い辺の外へ出す
	Vector3 pos = player.GetPos();
	const float left = pos.x - (rubbleAreaMin_.x - kRubblePushMargin);
	const float right = (rubbleAreaMax_.x + kRubblePushMargin) - pos.x;
	const float back = pos.z - (rubbleAreaMin_.z - kRubblePushMargin);
	const float front = (rubbleAreaMax_.z + kRubblePushMargin) - pos.z;
	if (left <= 0.0f || right <= 0.0f || back <= 0.0f || front <= 0.0f) return;

	const float nearest = (std::min)((std::min)(left, right), (std::min)(back, front));
	if (nearest == left) pos.x = rubbleAreaMin_.x - kRubblePushMargin;
	else if (nearest == right) pos.x = rubbleAreaMax_.x + kRubblePushMargin;
	else if (nearest == back) pos.z = rubbleAreaMin_.z - kRubblePushMargin;
	else pos.z = rubbleAreaMax_.z + kRubblePushMargin;
	player.SetPos(pos);
}
