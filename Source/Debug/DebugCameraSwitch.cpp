#include "DebugCameraSwitch.h"
#include "Camera/DebugCamera.h"
#include "Camera/PlayerCamera.h"
#include "Input.h"

void DebugCameraSwitch::Update(DebugCamera& debugCamera, const PlayerCamera& playerCamera)
{
	isStopPlayerRequested_ = false;

	const Input& input = Input::GetInstance();

	//F1:デバッグカメラのON/OFF
	if (input.IsTriggered("debugCamera"))
	{
		if (mode_ == Mode::None)
		{
			//今のプレイヤーカメラの位置・向きから始める
			debugCamera.CopyCamera(playerCamera);
			mode_ = Mode::Free;
			isStopPlayerRequested_ = true;
		}
		else
		{
			mode_ = Mode::None;
		}
		return;
	}

	//F2:カメラを動かす ⇔ カメラを置いたままプレイする
	if (input.IsTriggered("debugCameraMode"))
	{
		if (mode_ == Mode::Free)
		{
			//視点が飛ばないようにする
			debugCamera.Init();
			mode_ = Mode::Play;
		}
		else if (mode_ == Mode::Play)
		{
			debugCamera.Init();
			mode_ = Mode::Free;
			isStopPlayerRequested_ = true;
		}
	}
}

void DebugCameraSwitch::UpdateCamera(DebugCamera& debugCamera, PlayerCamera& playerCamera) const
{
	//カメラの更新
	switch (mode_)
	{
	case Mode::None:
		playerCamera.Update();
		break;

	case Mode::Free:
		debugCamera.Update();
		break;

	case Mode::Play:
		//プレイヤーの移動や射撃はプレイヤーカメラも動かし続ける
		playerCamera.Update();

		//そのあとデバッグカメラで上書き
		debugCamera.UpdateRenderSystem();
		break;
	}
}
