#pragma once
#include"Vector3.h"

class Stage;
class Player;
struct StageData;
class NoDisguiseArea
{
public:
	NoDisguiseArea() = default;
	~NoDisguiseArea() = default;

	void Init(const StageData& data, const Stage& stage);

	//書き換えるため参照にしておく
	void Update(Player& player);
	void Draw()const;

	/// <summary>
	/// 見破られたかどうかを返す関数
	/// </summary>
	/// <returns>見破られた場合はtrue,そうでない場合はfalseを返す</returns>
	bool IsDiscovered()const { return isDiscovered_; }

private:

	//変装できないエリアがあるステージかどうか
	bool hasNoDisguiseArea_ = false;

	//見破られたかどうか
	bool isDiscovered_ = false;

	//変装できないエリアの範囲
	Vector3 noDisguiseMin_ = { 0.0f,0.0f,0.0f };
	Vector3 noDisguiseMax_ = { 0.0f,0.0f,0.0f };
};

