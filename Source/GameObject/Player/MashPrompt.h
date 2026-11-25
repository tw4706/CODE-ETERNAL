#pragma once

/// <summary>
/// ボタン連打をうながす表示に渡す情報(連打を受け付けるステートが毎フレーム設定する)
/// </summary>
struct MashPrompt
{
	//連打を受け付けているかどうか
	bool isActive = false;

	//連打をやり切ったかどうか(表示を消しながら成功の演出をする)
	bool isSucceeded = false;

	//何のための連打か(「振りほどけ」など)
	const wchar_t* label = L"";

	//連打の進み具合(0から1)
	float progress = 0.0f;

	//残り時間の割合(0から1。制限時間がなければ負の値)
	float timeRate = -1.0f;

	//これまでに押された回数(押した瞬間の演出に使う)
	int pressCount = 0;

	//危ない連打かどうか(噛みつきなど。赤い演出にする)
	bool isDanger = false;
};
