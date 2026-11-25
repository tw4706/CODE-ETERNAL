#include "Input.h"
#include<Dxlib.h>
#include<algorithm>

namespace
{
	//左右スティックのlerpの割合
	constexpr float kStickLeftLerpRate = 0.5f;
	constexpr float kStickRightLerpRate = 0.15f;

	//左スティックの閾値
	constexpr float kStickLeftThereshould = 0.09f;

	//スティック入力の閾値
	constexpr float kStickThereshould = 0.5f;

	//左スティックのデッドゾーン
	constexpr float kSthickLeftDeadZone = 0.04f;

	//右スティックのデッドゾーン
	constexpr float kSthickRightDeadZone = 0.04f;

	//トリガーを押したとみなす値(0-255)
	constexpr int kTriggerThreshold = 30;
}

Input& Input::GetInstance()
{
	static Input instance;
	return instance;
}

Input::Input() :inputData_{}, lastInputData_{}, inputTable_{}
{
	//移動
	inputTable_["up"] = { {PeripheralType::keyboard,KEY_INPUT_UP},
						{PeripheralType::pad1,PAD_INPUT_UP},
						{PeripheralType::padXInput,XINPUT_BUTTON_DPAD_UP} };
	inputTable_["down"] = { {PeripheralType::keyboard,KEY_INPUT_DOWN},
						{PeripheralType::pad1,PAD_INPUT_DOWN},
						{PeripheralType::padXInput,XINPUT_BUTTON_DPAD_DOWN} };
	inputTable_["left"] = { {PeripheralType::keyboard,KEY_INPUT_LEFT},
						{PeripheralType::pad1,PAD_INPUT_LEFT},
						{PeripheralType::padXInput,XINPUT_BUTTON_DPAD_LEFT} };
	inputTable_["right"] = { {PeripheralType::keyboard,KEY_INPUT_RIGHT},
						{PeripheralType::pad1,PAD_INPUT_RIGHT},
						{PeripheralType::padXInput,XINPUT_BUTTON_DPAD_RIGHT} };

	//各アクションの行動
	inputTable_["aim"] = { {PeripheralType::keyboard,KEY_INPUT_L},
						{PeripheralType::pad1,PAD_INPUT_L},
						{PeripheralType::padXInputTrigger,kXInputLeftTrigger} };
	inputTable_["run"] = { {PeripheralType::keyboard,KEY_INPUT_D},
						{PeripheralType::pad1,PAD_INPUT_D},
						{PeripheralType::padXInput,XINPUT_BUTTON_LEFT_THUMB} };
	inputTable_["attack"] = { {PeripheralType::keyboard,KEY_INPUT_Z},
						{PeripheralType::pad1,PAD_INPUT_R},
						{PeripheralType::padXInputTrigger,kXInputRightTrigger} };
	inputTable_["reload"] = { {PeripheralType::keyboard,KEY_INPUT_R},
						{PeripheralType::pad1,PAD_INPUT_A},
						{PeripheralType::padXInput,XINPUT_BUTTON_X} };
	inputTable_["disguise"] = { {PeripheralType::keyboard,KEY_INPUT_C},
						{PeripheralType::pad1,PAD_INPUT_X},
						{PeripheralType::padXInput,XINPUT_BUTTON_Y} };
	inputTable_["kick"] = { {PeripheralType::keyboard,KEY_INPUT_F},
						{PeripheralType::pad1,PAD_INPUT_B},
						{PeripheralType::padXInput,XINPUT_BUTTON_A} };
	inputTable_["parry"] = { {PeripheralType::keyboard,KEY_INPUT_P},
						{PeripheralType::pad1,PAD_INPUT_Y},
						{PeripheralType::padXInput,XINPUT_BUTTON_LEFT_SHOULDER} };
	inputTable_["grab"] = { {PeripheralType::keyboard,KEY_INPUT_G},
						{PeripheralType::pad1,PAD_INPUT_B},
						{PeripheralType::padXInput,XINPUT_BUTTON_A} };
	inputTable_["pickup"] = { {PeripheralType::keyboard,KEY_INPUT_P},
						{PeripheralType::pad1,PAD_INPUT_C},
						{PeripheralType::padXInput,XINPUT_BUTTON_B} };
	inputTable_["next"] = { {PeripheralType::keyboard,KEY_INPUT_RETURN},
						{PeripheralType::pad1,PAD_INPUT_B},
						{PeripheralType::padXInput,XINPUT_BUTTON_A} };
	inputTable_["pause"] = { {PeripheralType::keyboard,KEY_INPUT_O},
						{PeripheralType::pad1,PAD_INPUT_M},
						{PeripheralType::padXInput,XINPUT_BUTTON_START} };
	inputTable_["back"] = { {PeripheralType::keyboard,KEY_INPUT_B},
						{PeripheralType::pad1,PAD_INPUT_C},
						{PeripheralType::padXInput,XINPUT_BUTTON_B} };

	//デバッグ
	//デバッグカメラの挙動
	inputTable_["debugCamera"] = { {PeripheralType::keyboard,KEY_INPUT_F1} };
	inputTable_["debugCameraMode"] = { {PeripheralType::keyboard,KEY_INPUT_F2} };
	inputTable_["debugCameraUp"] = { {PeripheralType::keyboard,KEY_INPUT_E} };
	inputTable_["debugCameraDown"] = { {PeripheralType::keyboard,KEY_INPUT_Q} };
	inputTable_["debugCameraFast"] = { {PeripheralType::keyboard,KEY_INPUT_LSHIFT} };

	//変な値が入らないように枠を開けておく
	for (const auto& input : inputTable_)
	{
		inputData_[input.first] = false;
		lastInputData_[input.first] = false;
	}
}

void Input::Update()
{
	//入力情報の取得
	char keyState[256];
	int padState = GetJoypadInputState(DX_INPUT_PAD1);
	GetHitKeyStateAll(keyState);
	lastInputData_ = inputData_;

	//決めた入力を使うときは本物の入力を読まない
	if (isVirtual_)
	{
		for (auto& input : inputData_)
		{
			input.second = std::find(virtualPressed_.begin(), virtualPressed_.end(), input.first) != virtualPressed_.end();
		}
		stickLeft_ = virtualStickLeft_;
		stickRight_ = { 0.0f,0.0f,0.0f };
		wasAnyPressed_ = isAnyPressed_;
		isAnyPressed_ = !virtualPressed_.empty();
		return;
	}

	//何か押しているか
	wasAnyPressed_ = isAnyPressed_;
	isAnyPressed_ = CheckHitKeyAll() != 0;

	//パッドが接続できているかどうか
	isXInputConnected_ = (GetJoypadXInputState(DX_INPUT_PAD1, &xInputState_) == 0);

	//アナログスティックの更新
	UpdateAnalogStick();

	//すべての入力イベントをチェック
	for (const auto& inputInfo : inputTable_)
	{
		auto& input = inputData_[inputInfo.first];
		for (const auto& state : inputInfo.second)
		{
			switch (state.type)
			{
			case PeripheralType::keyboard:
				input = keyState[state.id];
				break;
			case PeripheralType::pad1:

				//XInputがつながっていないときだけpad1の表を使う
				if (!isXInputConnected_)
				{
					input = (padState & state.id);
				}
				break;
			case PeripheralType::padXInput:
				if (isXInputConnected_)
				{
					input = (xInputState_.Buttons[state.id] != 0);
				}
				break;
			case PeripheralType::padXInputTrigger:
				if (isXInputConnected_)
				{
					int trigger = (state.id == kXInputLeftTrigger) ? xInputState_.LeftTrigger : xInputState_.RightTrigger;
					input = (trigger > kTriggerThreshold);
				}
				break;
			}
			if (input)
			{
				//必須!
				break;
			}
		}
	}

	//スティックの向きが閾値を超えるとそれに応じた入力とみなすことで
	//スティックでの入力もできるようにした
	if (isXInputConnected_)
	{
		if (stickLeft_.z > kStickThereshould)
		{
			inputData_["up"] = true;
		}
		if (stickLeft_.x < -kStickThereshould)
		{
			inputData_["left"] = true;
		}
		if (stickLeft_.z < -kStickThereshould)
		{
			inputData_["down"] = true;
		}
		if (stickLeft_.x > kStickThereshould)
		{
			inputData_["right"] = true;
		}
	}
}

void Input::SetVirtualInput(const std::vector<std::string>& pressedNames, const Vector3& stickLeft)
{
	virtualPressed_ = pressedNames;
	virtualStickLeft_ = stickLeft;
}

bool Input::IsPressed(const char* name) const
{
	return inputData_.at(name);
}

bool Input::IsTriggered(const char* name) const
{
	return inputData_.at(name) && !lastInputData_.at(name);
}

bool Input::IsAnyTriggered() const
{
	return isAnyPressed_ && !wasAnyPressed_;
}

void Input::UpdateAnalogStick()
{
	Vector3 stickLeft;
	Vector3 targetRight;

	//XInput対応コントローラが接続されているとき
	if (isXInputConnected_)
	{
		//XInputの生値(-32768～32767)を正規化して使う
		stickLeft = Vector3(xInputState_.ThumbLX / 32768.0f, 0.0f, xInputState_.ThumbLY / 32768.0f);
		targetRight = Vector3(-xInputState_.ThumbRX / 32768.0f, 0.0f, xInputState_.ThumbRY / 32768.0f);
	}
	else//XInput対応コントローラ以外の場合
	{
		//左スティックの取得
		int leftX, leftY;
		GetJoypadAnalogInput(&leftX, &leftY, DX_INPUT_PAD1);
		stickLeft = Vector3(leftX / 1000.0f, 0.0f, -leftY / 1000.0f);

		//右スティックの取得
		int rightX, rightY;
		GetJoypadAnalogInputRight(&rightX, &rightY, DX_INPUT_PAD1);
		targetRight = Vector3(-rightX / 1000.0f, 0.0f, -rightY / 1000.0f);
	}

	//左スティックのデッドゾーン
	if (stickLeft.LengthSq() < kSthickLeftDeadZone)
	{
		stickLeft = { 0,0,0 };
	}
	//右スティックのデッドゾーン
	if (targetRight.LengthSq() < kSthickRightDeadZone)
	{
		targetRight = { 0,0,0 };
	}

	//正規化
	if (stickLeft.LengthSq() > 1.0f)
	{
		stickLeft = stickLeft.Normalize();
	}

	//線形補間(Lerp)
	stickLeft_.x = Vector3::Lerp(stickLeft_.x, stickLeft.x, kStickLeftLerpRate);
	stickLeft_.z = Vector3::Lerp(stickLeft_.z, stickLeft.z, kStickLeftLerpRate);

	//線形補間(Lerp)
	stickRight_.x = Vector3::Lerp(stickRight_.x, targetRight.x, kStickRightLerpRate);
	stickRight_.z = Vector3::Lerp(stickRight_.z, targetRight.z, kStickRightLerpRate);

}

bool Input::HasMoveInput() const
{
	//方向キーのチェック
	if (IsPressed("up") || IsPressed("down") || IsPressed("left") || IsPressed("right"))
	{
		return true;
	}

	//左アナログスティックのチェック
	//スティック推している長さが基準以上なら入力しているようにする
	if (stickLeft_.LengthSq() > kStickLeftThereshould)
	{
		return true;
	}

	return false;
}

Vector3 Input::GetRawMoveInput() const
{
	//左アナログスティックの入力
	Vector3 inputDir = stickLeft_;

	//アナログスティックが入力されていないなら
	if (inputDir.LengthSq() <= 0.0f)
	{
		//速度を適用する
		if (IsPressed("up"))    inputDir.z += 1.0f;
		if (IsPressed("down"))  inputDir.z -= 1.0f;
		if (IsPressed("left"))  inputDir.x -= 1.0f;
		if (IsPressed("right")) inputDir.x += 1.0f;

		//正規化
		if (inputDir.LengthSq() > 1.0f)
		{
			inputDir = inputDir.Normalize();
		}
	}

	return inputDir;
}
