#pragma once
#include "Vector3.h"

class ShadowMap
{
public:
	ShadowMap() = default;

	/// <summary>
	/// シャドウマップを解放する
	/// </summary>
	~ShadowMap();

	//ハンドルを2つで持たないようにコピーさせない
	ShadowMap(const ShadowMap&) = delete;
	ShadowMap& operator=(const ShadowMap&) = delete;

	/// <summary>
	/// シャドウマップを作る
	/// </summary>
	void Init();

	/// <summary>
	/// center の周りを範囲にして、影の書き込みを始める
	/// </summary>
	/// <param name="center">影を描く範囲の中心</param>
	void BeginDraw(const Vector3& center);

	/// <summary>
	/// 影の書き込みを終える
	/// </summary>
	void EndDraw();

	/// <summary>
	/// このあと描くモデルに影を落とす
	/// </summary>
	void Apply() const;

	/// <summary>
	/// 影を落とすのをやめる
	/// </summary>
	void Unapply() const;

private:
	//シャドウマップのハンドル
	int handle_ = -1;
};
