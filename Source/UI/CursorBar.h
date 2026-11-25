#pragma once

/// <summary>
/// 光の帯のカーソル
/// </summary>
class CursorBar
{
public:
	CursorBar();
	~CursorBar();

	//コピーを禁止
	CursorBar(const CursorBar&) = delete;
	CursorBar& operator=(const CursorBar&) = delete;

	/// <summary>
	/// 画像を読み込む
	/// </summary>
	void Init();

	/// <summary>
	/// 次に目標を決めたとき、すぐその位置に出す
	/// </summary>
	void Reset();

	/// <summary>
	/// 帯の中心を合わせる位置を決める
	/// </summary>
	/// <param name="centerX">中心のX</param>
	/// <param name="centerY">中心のY</param>
	void SetTarget(float centerX, float centerY);

	/// <summary>
	/// 目標へ寄せる
	/// </summary>
	void Update();

	void Draw() const;

private:
	//帯の画像
	int handle_ = -1;
	int graphWidth_ = 0;
	int graphHeight_ = 0;

	//今の中心
	float posX_ = 0.0f;
	float posY_ = 0.0f;

	//目標の中心
	float targetX_ = 0.0f;
	float targetY_ = 0.0f;

	//目標が決まっているか
	bool hasTarget_ = false;

	//前のフレームの時刻(マイクロ秒)
	long long prevCount_ = 0;
};
