#pragma once
#include "FontHandle.h"
#include "Vector3.h"
#include <string>
#include <vector>

/// <summary>
/// 範囲にいる間、画面の左上にボタンと行動の名前を出し続ける
/// </summary>
class StageHint
{
public:
	/// <summary>
	/// 出し終わりにする条件
	/// </summary>
	enum class ClearType
	{
		Leave,		//範囲から出たら引っ込む
		Disguise,	//変装したらクリア
		Kill,		//範囲の中の敵がいなくなったらクリア
	};

	/// <summary>
	/// ヒントを出す範囲
	/// </summary>
	struct Zone
	{
		Vector3 min;
		Vector3 max;
		std::vector<std::wstring> buttons;	//ボタン(LT+RTのように+でつなげる)
		std::vector<std::wstring> actions;	//ボタンごとの行動の名前
		std::wstring note;					//下に小さく出す補足(空なら出さない)
		ClearType clearType = ClearType::Leave;
		bool isCleared = false;				//クリア条件を満たしたか
	};

	/// <summary>
	/// 文字からクリア条件に変換する
	/// </summary>
	static ClearType ToClearType(const std::string& name);

	void Init();

	/// <summary>
	/// ヒントの範囲の設定
	/// </summary>
	void SetZones(std::vector<Zone> zones);

	/// <summary>
	/// 範囲の切り替えとクリアの判定
	/// </summary>
	void Update(const Vector3& playerPos, bool isDisguising, const std::vector<Vector3>& enemyPositions, float deltaTime);

	/// <summary>
	/// 範囲と関係なく、画面の中央にボタンを大きく出し続ける(HidePromptまで)
	/// </summary>
	void ShowPrompt(const std::wstring& button, const std::wstring& action);

	/// <summary>
	/// ShowPromptで出したボタンを消す
	/// </summary>
	void HidePrompt() { isPromptActive_ = false; }

	void Draw() const;

private:
	int FindZone(const Vector3& pos) const;
	static bool IsInside(const Zone& zone, const Vector3& pos);
	bool IsClearMet(const Zone& zone, bool isDisguising, const std::vector<Vector3>& enemyPositions) const;

	/// <summary>
	/// 左上の一覧の描画
	/// </summary>
	void DrawList(const Zone& zone, float alpha) const;

	/// <summary>
	/// 中央の大きなボタンの描画
	/// </summary>
	void DrawPrompt() const;

	//ヒントの範囲
	std::vector<Zone> zones_;

	//今出しているヒントの番号
	int current_ = -1;

	//出ている濃さ(0から1)
	float alpha_ = 0.0f;

	//クリアを見せる残り時間
	float clearTimer_ = 0.0f;

	//ShowPromptで出しているボタン
	std::wstring promptButton_;
	std::wstring promptAction_;
	bool isPromptActive_ = false;

	//フォント
	FontHandle labelFont_;
	FontHandle buttonFont_;
	FontHandle noteFont_;
	FontHandle headFont_;
	FontHandle promptFont_;
};
