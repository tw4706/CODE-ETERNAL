#pragma once

/// <summary>
/// 画面のフェードイン・フェードアウト
/// </summary>
class Fade
{
public:
	/// <summary>
	/// 真っ暗から明るくする
	/// </summary>
	void StartFadeIn();

	/// <summary>
	/// 暗くする
	/// </summary>
	void StartFadeOut();

	void Update();
	void Draw() const;

	/// <summary>
	/// フェード中かどうか
	/// </summary>
	bool IsFading() const { return state_ == State::FadeIn || state_ == State::FadeOut; }

	/// <summary>
	/// 暗くなりきったかどうか
	/// </summary>
	bool IsFadeOutEnd() const { return state_ == State::FadeOutEnd; }

private:
	enum class State
	{
		None,		//フェードしていない
		FadeIn,		//明るくしている
		FadeOut,	//暗くしている
		FadeOutEnd,	//暗くなりきった
	};
	State state_ = State::None;

	int frame_ = 0;
};
