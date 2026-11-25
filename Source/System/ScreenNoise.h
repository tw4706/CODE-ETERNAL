#pragma once

/// <summary>
/// 画面のざらつき・走査線・四隅の暗さ・ちらつき
/// </summary>
class ScreenNoise
{
public:
	void Update();
	void Draw() const;

private:
	//ちらつきの残りフレーム
	int flickerFrame_ = 0;

	//次のちらつきまでのフレーム
	int flickerWait_ = 0;

	//流れる帯の高さ
	int bandY_ = 0;
};
