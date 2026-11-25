#include "PlayerStateKnifeAttack.h"
#include "Player/Player.h"
#include "Input.h"
#include "SoundManager.h"

PlayerStateKnifeAttack::PlayerStateKnifeAttack(std::weak_ptr<Player> pPlayer) :
	PlayerStateBase(pPlayer)
{
}

void PlayerStateKnifeAttack::Enter()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	pPlayer->ChangeAnimation(Animation::AnimationState::KnifeAttack1);

	pPlayer->SetIsDisplayPistol(false);

	//速度をリセットして完全に停止
	pPlayer->StopMove();

	//攻撃の開始
	pPlayer->StartAttack();
	pPlayer->PlayVoice(SoundManager::VoiceType::Knife);
	SoundManager::GetInstance().PlaySe(SoundManager::SeType::Knife);
	pPlayer->EmitNoise(pPlayer->GetParam().knifeNoise, NoiseBoard::NoiseType::Action);
}

void PlayerStateKnifeAttack::Update()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	//攻撃ボタンが押されたかつ現在のコンボが最大より小さいコンボの場合
	if (Input::GetInstance().IsTriggered("attack") && currentCombo_ < pPlayer->GetParam().knifeMaxCombo - 1)
	{
		isNextCombo_ = true;
	}

	//コンボ1のアニメーションが終了したとき
	if (pPlayer->IsAnimationEnd())
	{
		//予約フラグが立っていたら
		if (isNextCombo_)
		{
			//現在のコンボを進める
			currentCombo_++;
			isNextCombo_ = false;

			//コンボ2アニメーションに進める
			pPlayer->ChangeAnimation(Animation::AnimationState::KnifeAttack2);

			//1段目で当てた敵にも当たるよう、攻撃をやり直す
			pPlayer->StartAttack();
			return;
		}
		else
		{
			//状態に応じて遷移先に戻る
			ReturnState();
			return;
		}
	}
}

void PlayerStateKnifeAttack::Exit()
{
	auto pPlayer = pPlayer_.lock();
	if (!pPlayer) return;

	pPlayer->SetIsDisplayPistol(true);

	//被弾などで途中で抜けたときも攻撃を終わらせる
	pPlayer->EndAttack();
}
