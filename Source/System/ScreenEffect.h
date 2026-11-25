#pragma once

/// <summary>
/// 画面全体にかける演出(投げ飛ばされたときの赤い画面と放射状のブラー)
/// </summary>
class ScreenEffect
{
public:
	/// <summary>
	/// 投げ飛ばされたときの演出を始める
	/// </summary>
	/// <param name="time">演出の時間</param>
	static void StartThrowEffect(float time);

	/// <summary>
	/// 今の画面に演出を重ねて描画する(3Dを描き終わった後、HUDより前に呼ぶ)
	/// </summary>
	static void Draw();

private:
	//演出の残り時間
	static inline float timer_ = 0.0f;

	//演出の長さ
	static inline float duration_ = 1.0f;

	//画面を写し取るグラフィック
	static inline int captureH_ = -1;
};
