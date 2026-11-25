#include "Stage.h"
#include "StageData.h"
#include "Collider/PolygonCollider.h"
#include "Matrix4x4.h"
#include "Game.h"
#include <DxLib.h>
#include <cassert>
#include <algorithm>

namespace
{
	//当たり判定用の空間分割数
	constexpr int kCollDivNum = 8;

	//床面を探す線をステージの上下にはみ出させる量
	constexpr float kRayMargin = 10.0f;

	//マス座標の基準にする目印のフレーム名
	const wchar_t* const kStartMarkerName = L"Start_Marker";
	const wchar_t* const kGoalMarkerName = L"Goal_Marker";

	//設計図での目印のマス座標(ステージ設計シートのSとG)
	//スコアアタックのステージも同じマスに目印を置いているので共通で使う
	constexpr float kStartCellX = 1.0f;
	constexpr float kStartCellY = 14.0f;
	constexpr float kGoalCellX = 17.0f;
	constexpr float kGoalCellY = 1.0f;
}

Stage::Stage()
{
}

Stage::~Stage()
{
}

void Stage::Init()
{
	//当たり判定用のモデルの読み込み
	assert(!collisionModelPath_.empty() && "SetCollisionModelPathでモデルのパスを設定してください");
	model_.Load(collisionModelPath_.c_str());

	//描画用のモデルがあれば読み込む
	if (!drawModelPath_.empty())
	{
		drawModel_.Load(drawModelPath_.c_str());
	}

	//モデルの行列の設定
	model_.SetMatrix(GetWorldMatrix());

	//当たり判定情報の構築
	//ステージは動かないので構築は最初の1回だけ
	MV1SetupCollInfo(model_.GetHandle(), -1, kCollDivNum, kCollDivNum, kCollDivNum);

	//当たり判定の設定
	SetSide(Side::Neutral);
	SetIsStatic(true);
	AddComponent(std::make_unique<PolygonCollider>(model_.GetHandle()));

	CalcCellTransform();
}

void Stage::Update()
{
}

void Stage::Draw()
{
	//モデルの行列の設定
	model_.SetMatrix(GetWorldMatrix());

	//描画用のモデルがあればそちらだけを描画する
	if (!drawModelPath_.empty())
	{
		drawModel_.SetMatrix(GetWorldMatrix());
		drawModel_.Draw();
		return;
	}

	model_.Draw();
}

void Stage::PlaceCenterAt(const Vector3& target)
{
	int handle = model_.GetHandle();

	//現在の配置でのステージ全体の範囲を取得
	MV1SetupReferenceMesh(handle, -1, TRUE);

	//参照用メッシュの取得(MinPositionとMaxPositionを使うため)
	MV1_REF_POLYGONLIST refMesh = MV1GetReferenceMesh(handle, -1, TRUE);

	//ステージの範囲の最小座標と最大座標
	Vector3 minPos = refMesh.MinPosition;
	Vector3 maxPos = refMesh.MaxPosition;

	//参照用メッシュの後始末を行う
	MV1TerminateReferenceMesh(handle, -1, TRUE);

	//XZ平面での中心
	Vector3 center = (minPos + maxPos) * Game::kHalf;

	//中心の真上から真下へ線を飛ばして床面の高さを求める
	float floorY = maxPos.y;

	//線の始点と終点を作る
	VECTOR start = VGet(center.x, maxPos.y + kRayMargin, center.z);
	VECTOR end = VGet(center.x, minPos.y - kRayMargin, center.z);

	//線とステージの当たり判定を行う
	MV1_COLL_RESULT_POLY hit = MV1CollCheck_Line(handle, -1, start, end);

	//当たっていたらそこを高さとする
	if (hit.HitFlag)
	{
		floorY = hit.HitPosition.y;
	}

	//床面の中心がtargetに来るように移動
	pos_ += target - Vector3(center.x, floorY, center.z);

	//モデルの行列の設定
	model_.SetMatrix(GetWorldMatrix());

	//移動したので当たり判定情報を更新
	MV1RefreshCollInfo(handle, -1);

	CalcCellTransform();
}

Vector3 Stage::CellToWorld(float cellX, float cellY) const
{
	return Vector3(cellOrigin_.x + cellX * cellStepX_, cellOrigin_.y, cellOrigin_.z + cellY * cellStepZ_);
}

std::optional<Vector3> Stage::FindMarkerPos(const wchar_t* frameName) const
{
	int frame = model_.SearchFrame(frameName);
	if (frame < 0) return std::nullopt;

	return GetFrameCenter(frame);
}

void Stage::CalcCellTransform()
{
	int startFrame = model_.SearchFrame(kStartMarkerName);
	int goalFrame = model_.SearchFrame(kGoalMarkerName);
	assert(startFrame >= 0 && goalFrame >= 0);
	if (startFrame < 0 || goalFrame < 0) return;

	Vector3 startPos = GetFrameCenter(startFrame);
	Vector3 goalPos = GetFrameCenter(goalFrame);

	//2つの目印の距離を間のマス数で割って、1マスあたりの移動量を求める
	//向きと縮尺はモデルの配置から決まるので、ここでは符号も含めてそのまま使う
	cellStepX_ = (goalPos.x - startPos.x) / (kGoalCellX - kStartCellX);
	cellStepZ_ = (goalPos.z - startPos.z) / (kGoalCellY - kStartCellY);

	//スタートの目印からマス(0,0)まで戻した位置を原点にする
	cellOrigin_ = Vector3(
		startPos.x - kStartCellX * cellStepX_,
		startPos.y,
		startPos.z - kStartCellY * cellStepZ_);
}

Vector3 Stage::GetFrameCenter(int frameIndex) const
{
	int handle = model_.GetHandle();

	//今の配置でのフレームの範囲を取得
	MV1SetupReferenceMesh(handle, frameIndex, TRUE);
	MV1_REF_POLYGONLIST refMesh = MV1GetReferenceMesh(handle, frameIndex, TRUE);
	Vector3 minPos = refMesh.MinPosition;
	Vector3 maxPos = refMesh.MaxPosition;
	MV1TerminateReferenceMesh(handle, frameIndex, TRUE);

	//目印は床に置いた薄い板なので、底の高さを床の高さとして使う
	Vector3 center = (minPos + maxPos) * Game::kHalf;
	center.y = minPos.y;
	return center;
}

void Stage::HideMaterial(const std::wstring& materialName)
{
	const int handle = drawModelPath_.empty() ? model_.GetHandle() : drawModel_.GetHandle();

	for (int mesh = 0; mesh < MV1GetMeshNum(handle); ++mesh)
	{
		const TCHAR* name = MV1GetMaterialName(handle, MV1GetMeshMaterial(handle, mesh));
		if (name && materialName == name) MV1SetMeshVisible(handle, mesh, FALSE);
	}
}

void Stage::CellRectToWorld(const Cell& minCell, const Cell& maxCell, Vector3& outMin, Vector3& outMax) const
{
	//両端のマスも含むように、半マス外側の角をワールド座標にする
	const Vector3 corner1 = CellToWorld(minCell.x - 0.5f, minCell.y - 0.5f);
	const Vector3 corner2 = CellToWorld(maxCell.x + 0.5f, maxCell.y + 0.5f);

	//XとZをそれぞれ小さい側・大きい側に分ける
	outMin = Vector3((std::min)(corner1.x, corner2.x), corner1.y, (std::min)(corner1.z, corner2.z));
	outMax = Vector3((std::max)(corner1.x, corner2.x), corner1.y, (std::max)(corner1.z, corner2.z));
}
