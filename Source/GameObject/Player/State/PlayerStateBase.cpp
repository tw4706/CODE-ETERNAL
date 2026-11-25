#include "PlayerStateBase.h"
#include "PlayerStateIdle.h"
#include "PlayerStateWalk.h"
#include "PlayerStateAim.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"
#include "Input.h"

PlayerStateBase::PlayerStateBase(std::weak_ptr<Player> pPlayer) :
	pPlayer_(pPlayer)
{
}

void PlayerStateBase::MoveInput(float speedRate, bool isMoveDir)
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//入力方向の取得
	Vector3 inputDir = Input::GetInstance().GetRawMoveInput();

	//プレイヤーカメラの取得
	PlayerCamera* playerCamera = pPlayer->GetCamera();

	if (playerCamera)
	{
		float cameraYaw = playerCamera->GetYaw();

		//カメラはyaw=0のとき-Z方向を向いているので、入力を反転してからカメラの向きに回す
		Matrix4x4 rotMat = Matrix4x4::RotateY(cameraYaw);
		inputDir = rotMat.TransformDirection(-inputDir);

		if (isMoveDir)
		{
			//入力が十分にあるときだけUpdateRotateを呼ぶ
			if (inputDir.LengthSq() > 0.0001f)
			{
				//向いている向きを入力方向に合わせる
				pPlayer->UpdateRotate(Character::DirToYaw(inputDir));
			}
		}
		else
		{
			//移動中は常にカメラ正面を向くようにする
			pPlayer->UpdateRotate(cameraYaw);
		}

	}

	//移動速度の設定
	Vector3 velocity = pPlayer->GetMoveComponent()->GetVelocity();

	velocity.x = inputDir.x * pPlayer->GetMoveSpeed() * speedRate;
	velocity.z = inputDir.z * pPlayer->GetMoveSpeed() * speedRate;

	pPlayer->GetMoveComponent()->SetVelocity(velocity);
}

void PlayerStateBase::ReturnState()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//構えたままなら構え状態に戻る
	if (Input::GetInstance().IsPressed("aim"))
	{
		pPlayer->ChangeState(std::make_shared<PlayerStateAim>(pPlayer_));
		return;
	}

	//移動入力に合わせて歩きか待機に戻る
	if (Input::GetInstance().HasMoveInput())
	{
		pPlayer->ChangeState(std::make_shared<PlayerStateWalk>(pPlayer_));
		return;
	}

	pPlayer->ChangeState(std::make_shared<PlayerStateIdle>(pPlayer_));
}