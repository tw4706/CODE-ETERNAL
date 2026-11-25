#pragma once
#include "Collidable.h"
#include "Model.h"
#include <cmath>
#include <optional>
#include <string>

struct Cell;

class Stage :public Collidable
{
public:
	Stage();
	~Stage() override;

	void Init() override;
	void Update() override;
	void Draw() override;

	/// <summary>
	/// 当たり判定用のモデルのパスを設定する
	/// ナビメッシュと目印もこのモデルから読む。描画用のモデルがあるときは描画しない
	/// </summary>
	/// <param name="path">当たり判定用のステージモデルのパス</param>
	void SetCollisionModelPath(const std::wstring& path) { collisionModelPath_ = path; }

	/// <summary>
	/// 描画用のモデルのパスを設定する(Initより前に呼ぶ)
	/// 空のときは当たり判定用のモデルをそのまま描画する
	/// </summary>
	/// <param name="path">描画用のステージモデルのパス</param>
	void SetDrawModelPath(const std::wstring& path) { drawModelPath_ = path; }

	/// <summary>
	/// モデルハンドルの取得
	/// </summary>
	/// <returns>ステージのモデルハンドル</returns>
	int GetModelHandle() const { return model_.GetHandle(); }

	/// <summary>
	/// ステージの床面の中心が指定した位置に来るように配置する
	/// </summary>
	/// <param name="target">床面の中心を合わせる位置</param>
	void PlaceCenterAt(const Vector3& target);

	/// <summary>
	/// 設計図のマス座標をワールド座標に変換する
	/// </summary>
	/// <param name="cellX">マスのx(東に増える)</param>
	/// <param name="cellY">マスのy(南に増える)</param>
	/// <returns>マスの中心のワールド座標(高さは床の高さ)</returns>
	Vector3 CellToWorld(float cellX, float cellY) const;

	/// <summary>
	/// マスの範囲(両端のマスも含む)を、ワールド座標の最小・最大にする
	/// </summary>
	/// <param name="minCell">範囲の北西の角のマス</param>
	/// <param name="maxCell">範囲の南東の角のマス</param>
	/// <param name="outMin">XとZが小さい側の角(yは床の高さ)</param>
	/// <param name="outMax">XとZが大きい側の角(yは床の高さ)</param>
	void CellRectToWorld(const Cell& minCell, const Cell& maxCell, Vector3& outMin, Vector3& outMax) const;

	/// <summary>
	/// 目印のフレームの位置を探す(湧き地点の目印など)
	/// </summary>
	/// <param name="frameName">目印のフレーム名</param>
	/// <returns>目印の床の中心。見つからなければnullopt</returns>
	std::optional<Vector3> FindMarkerPos(const wchar_t* frameName) const;

	/// <summary>
	/// 描画用のモデルから、指定したマテリアルの面を消す(Initより後に呼ぶ)
	/// </summary>
	/// <param name="materialName">マテリアルの名前</param>
	void HideMaterial(const std::wstring& materialName);

	/// <summary>
	/// 1マスの大きさ
	/// </summary>
	float GetCellSize() const { return std::abs(cellStepX_); }

private:

	/// <summary>
	/// スタートとゴールの目印から、マス座標の変換に使う値を求める
	/// </summary>
	void CalcCellTransform();

	/// <summary>
	/// フレームのメッシュの中心を取得する
	/// </summary>
	/// <param name="frameIndex">フレーム番号</param>
	/// <returns>XZはメッシュの中心、Yはメッシュの底の高さ</returns>
	Vector3 GetFrameCenter(int frameIndex) const;

private:
	//当たり判定用のモデル
	Model model_;

	//当たり判定用のモデルのパス
	std::wstring collisionModelPath_;

	//描画用のモデル
	Model drawModel_;

	//描画用のモデルのパス
	std::wstring drawModelPath_;

	//マス(0,0)の中心のワールド座標
	Vector3 cellOrigin_;

	//マスが1つ東に進んだときのX方向の移動量
	float cellStepX_ = 0.0f;

	//マスが1つ南に進んだときのZ方向の移動量
	float cellStepZ_ = 0.0f;
};

