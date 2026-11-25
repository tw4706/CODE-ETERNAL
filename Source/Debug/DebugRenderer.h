#pragma once
#include "Vector3.h"
#include <string>
#include <vector>

/// <summary>
/// デバッグ描画の種類(種類ごとに表示のオン/オフができる)
/// </summary>
enum class DebugCategory
{
	Grid,			//床のグリッド
	NavMesh,		//ナビメッシュ
	Collider,		//当たり判定
	EnemyView,		//敵の視界
	EnemyChase,		//敵の追跡範囲
	EnemyPath,		//敵の経路
	EnemyPatrol,	//敵の巡回ポイント
	PlayerAim,		//プレイヤーの銃口とレイ
	Camera,			//デバッグカメラ中のプレイヤーカメラ
	Noise,			//敵に聞こえる音のイベント
	EnemyAttack,	//敵の攻撃権
	Text,			//画面左上の文字
	Num,
};

/// <summary>
/// デバッグ描画の窓口(シングルトン)
/// 各クラスは描いてほしいものを頼むだけで、まとめて描くのはこのクラス
/// Debugビルドでだけ動き、Releaseでは何もしない
/// </summary>
class DebugRenderer
{
public:
	static DebugRenderer& GetInstance();

	//コピーを禁止
	DebugRenderer(const DebugRenderer&) = delete;
	DebugRenderer& operator=(const DebugRenderer&) = delete;

	/// <summary>
	/// 線を頼む
	/// </summary>
	void Line(const Vector3& start, const Vector3& end, unsigned int color, DebugCategory category);

	/// <summary>
	/// 球を頼む
	/// </summary>
	/// <param name="isFill">塗りつぶすか</param>
	/// <param name="divNum">分割数</param>
	void Sphere(const Vector3& center, float radius, unsigned int color, bool isFill, DebugCategory category, int divNum = 8);

	/// <summary>
	/// カプセルを頼む
	/// </summary>
	void Capsule(const Vector3& start, const Vector3& end, float radius, unsigned int color, bool isFill, DebugCategory category, int divNum = 8);

	/// <summary>
	/// 画面左上の文字を頼む(頼んだ順に上から並ぶ)
	/// </summary>
	/// <param name="format">DrawFormatStringと同じ書き方</param>
	void Text(unsigned int color, const wchar_t* format, ...);

	/// <summary>
	/// 頼まれた3Dの図形をまとめて描いて空にする(3Dの描画が終わったあと、2DのUIより前に呼ぶ)
	/// </summary>
	void Draw3D();

	/// <summary>
	/// 頼まれた文字をまとめて描いて空にする
	/// </summary>
	void Draw2D();

	/// <summary>
	/// 種類ごとのオン/オフを切り替えるImGuiのウィンドウ
	/// </summary>
	void DrawGui();

	bool IsEnabled(DebugCategory category) const;

private:
	DebugRenderer();

	struct LineRequest
	{
		Vector3 start;
		Vector3 end;
		unsigned int color;
	};

	struct SphereRequest
	{
		Vector3 center;
		float radius;
		unsigned int color;
		bool isFill;
		int divNum;
	};

	struct CapsuleRequest
	{
		Vector3 start;
		Vector3 end;
		float radius;
		unsigned int color;
		bool isFill;
		int divNum;
	};

	struct TextRequest
	{
		std::wstring text;
		unsigned int color;
	};

	std::vector<LineRequest> lines_;
	std::vector<SphereRequest> spheres_;
	std::vector<CapsuleRequest> capsules_;
	std::vector<TextRequest> texts_;

	//種類ごとに表示するか
	bool isEnabled_[static_cast<int>(DebugCategory::Num)];
};
