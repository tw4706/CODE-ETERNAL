#include "PlayerStateGrab.h"
#include "PlayerStateIdle.h"
#include "Player/Player.h"
#include "Camera/PlayerCamera.h"
#include "Enemy/EnemyBase.h"
#include "GameTime.h"
#include "Input.h"
#include "SoundManager.h"

namespace
{
	//アニメーション終了時間
	constexpr float kGrabTimeLimit = 3.0f;

	//最大ボタンのプレス数
	constexpr int kMaxPressButtonCount = 5;

	//噛まれた瞬間のヒットストップの時間
	constexpr float kBiteHitStopTime = 0.05f;

	//ナイフが刺さるフレーム
	constexpr float kCounterHitFrame = 35.0f;

	//ナイフが当たった後に通常カメラへ戻し始めるフレーム
	constexpr float kCounterCameraReturnFrame = 40.0f;
}

PlayerStateGrab::PlayerStateGrab(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateGrab::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	pPlayer->ChangeAnimation(Animation::AnimationState::GrabbedStart);

	//速度をリセットして完全に停止
	pPlayer->StopMove();

	auto attacker = pPlayer->GetGrabber();

	//掴んできた敵の方を向く
	if (attacker)
	{
		Vector3 rotate = pPlayer->GetRotate();
		rotate.y = Character::DirToYaw(attacker->GetPos() - pPlayer->GetPos());
		pPlayer->SetRotate(rotate);
	}

	//カメラと掴んでいる敵が存在する場合
	auto pCamera = pPlayer->GetCamera();
	if (pCamera && attacker)
	{
		//噛みつきイベントを開始
		pCamera->StartBiteEvent(attacker->GetPos(),kGrabTimeLimit);
	}

	//ヒットストップ
	GameTime::StartHitStop(kBiteHitStopTime);
	pPlayer->PlayPlayerBlood();
}

void PlayerStateGrab::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//ナイフで反撃中
	if (isEscaping_)
	{
		//ナイフが刺さったらダメージを与えてノックバックさせる
		if (!isCounterHit_ && pPlayer->GetAnimTime() >= kCounterHitFrame)
		{
			isCounterHit_ = true;

			if (auto attacker = pPlayer->GetGrabber())
			{
				attacker->OnDamage(pPlayer->GetParam().struggleDamage);

				if (auto pEnemy = std::dynamic_pointer_cast<EnemyBase>(attacker))
				{
					//ゾンビの首から血のエフェクトを出す
					pPlayer->PlayKnifeBlood(pEnemy->GetNeckPos(), pEnemy->GetPos() - pPlayer->GetPos(), pEnemy->GetPos());

					pEnemy->Knockback(pPlayer->GetPos());
				}
			}

			//敵を離す
			pPlayer->ClearGrabber();
		}

		//ナイフが当たった後に通常カメラへ戻し始める
		if (pPlayer->GetAnimTime() >= kCounterCameraReturnFrame)
		{
			if (auto pCamera = pPlayer->GetCamera())
			{
				pCamera->EndEvent();
			}
		}

		//反撃のアニメーションが終わったらIdleに遷移
		if (pPlayer->IsAnimationEnd())
		{
			pPlayer->ChangeState(std::make_shared<PlayerStateIdle>(pPlayer_));
		}
		return;
	}

	//掴んできた敵の取得
	auto attacker = pPlayer->GetGrabber();

	if (attacker == nullptr)
	{
		pPlayer->ChangeState(std::make_shared<PlayerStateIdle>(pPlayer_));
		return;
	}

	//掴まれ始めが終わったら掴まれ中のループへ
	if (pPlayer->IsAnimationEnd())
	{
		pPlayer->ChangeAnimation(Animation::AnimationState::GrabbedLoop);
	}

	time_ += GameTime::GetDeltaTime();

	//掴みのボタンが押されたらカウントを増やしていく
	if (Input::GetInstance().IsTriggered("grab"))
	{
		pressButtonCount_++;
	}

	//連打の表示を更新
	MashPrompt prompt;
	prompt.label = L"振りほどけ";
	prompt.isDanger = true;
	prompt.pressCount = pressButtonCount_;
	prompt.progress = static_cast<float>(pressButtonCount_) / kMaxPressButtonCount;
	prompt.timeRate = 1.0f - time_ / kGrabTimeLimit;

	//ボタン連打回数が最大回数を超えたらナイフで反撃する
	if (pressButtonCount_ >= kMaxPressButtonCount)
	{
		//やり切ったことを表示に伝える
		prompt.isSucceeded = true;
		pPlayer->SetMashPrompt(prompt);

		//刺すまで敵は離さない
		pPlayer->SetIsDisplayPistol(false);
		pPlayer->ChangeAnimation(Animation::AnimationState::GrabbedKnifeCounter);
		isEscaping_ = true;
		return;
	}

	prompt.isActive = true;
	pPlayer->SetMashPrompt(prompt);

	//時間がアニメーション終了時間を超えたらプレイヤーがダメージを受けてからIdleに遷移
	if (time_ >= kGrabTimeLimit)
	{
		pPlayer->OnDamage(pPlayer->GetParam().grabFailDamage);
		pPlayer->ChangeState(std::make_shared<PlayerStateIdle>(pPlayer_));
		return;
	}
}

void PlayerStateGrab::Exit()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//掴んでいる敵の削除
	pPlayer->ClearGrabber();

	//連打の表示を消す
	pPlayer->ClearMashPrompt();

	//銃の表示に戻す
	pPlayer->SetIsDisplayPistol(true);

	//噛みつきイベントを終了
	if (auto pCamera = pPlayer->GetCamera())
	{
		pCamera->EndEvent();
	}
}
