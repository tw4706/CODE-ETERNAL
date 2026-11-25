#pragma once
class GameTime
{
public:

	/// <summary>
	/// 経過時間の設定
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	static void SetDeltaTime(float deltaTime)
	{
		realDeltaTime_ = deltaTime;

		//ヒットストップ中は経過時間を0にして、アニメーションや移動を止める
		if (hitStopTime_ > 0.0f)
		{
			hitStopTime_ -= deltaTime;
			deltaTime_ = 0.0f;
			return;
		}

		//スロー中は経過時間に倍率をかける
		if (slowTime_ > 0.0f)
		{
			slowTime_ -= deltaTime;
			deltaTime *= slowScale_;
		}

		deltaTime_ = deltaTime;
	}

	/// <summary>
	/// スローの開始
	/// ヒットストップ中は止まったままで、明けてからスローになる
	/// </summary>
	/// <param name="scale">時間の倍率(0.3なら3割の速さ)</param>
	/// <param name="time">スローにする時間(実時間の秒)</param>
	static void StartSlow(float scale, float time)
	{
		slowScale_ = scale;
		if (time > slowTime_) slowTime_ = time;
	}

	/// <summary>
	/// ヒットストップの開始
	/// 次のフレームから指定した時間だけゲームの時間を止める
	/// </summary>
	/// <param name="time">止める時間</param>
	static void StartHitStop(float time)
	{
		//同じフレームに何回呼ばれても、長い方だけを使う
		if (time > hitStopTime_) hitStopTime_ = time;
	}

	/// <summary>
	/// 経過時間の取得
	/// </summary>
	/// <returns></returns>
	static float GetDeltaTime() { return deltaTime_; }

	/// <summary>
	/// スローやヒットストップに関係ない経過時間の取得(UIなど)
	/// </summary>
	static float GetRealDeltaTime() { return realDeltaTime_; }

	/// <summary>
	/// スローをすぐに終える
	/// </summary>
	static void StopSlow() { slowTime_ = 0.0f; }

private:
	//経過時間
	static inline float deltaTime_ = 0.0f;

	//スローやヒットストップに関係ない経過時間
	static inline float realDeltaTime_ = 0.0f;

	//ヒットストップの残り時間
	static inline float hitStopTime_ = 0.0f;

	//スローの残り時間
	static inline float slowTime_ = 0.0f;

	//スロー中の時間の倍率
	static inline float slowScale_ = 1.0f;
};

