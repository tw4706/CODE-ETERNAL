#include "FightTutorial.h"
#include "Enemy/EnemyBase.h"
#include "Player/Player.h"
#include "GameTime.h"
#include "Input.h"
#include <algorithm>

namespace
{
	//スロー中の時間の倍率
	constexpr float kSlowScale = 0.05f;

	//スローを保つために毎フレーム延ばす時間
	constexpr float kSlowKeepTime = 0.1f;

	//押されなくても終える時間(実時間)
	constexpr float kMaxSlowTime = 3.0f;
	constexpr float kMaxShootTime = 6.0f;

	//この距離より近くに気づいた敵が来たら構えを教える
	constexpr float kAimTriggerDistance = 700.0f;

	//画面の演出が出る・消える時間
	constexpr float kEffectInTime = 0.15f;
	constexpr float kEffectOutTime = 0.3f;
}

void FightTutorial::Update(const std::vector<std::shared_ptr<EnemyBase>>& enemies, const Player& player, float realDeltaTime)
{
	startedStep_ = Step::None;
	isEnded_ = false;

	//スローにするのは構えと蹴りだけ
	const bool isSlow = step_ == Step::Aim || step_ == Step::Kick;
	if (isSlow)
	{
		effectRate_ = (std::min)(effectRate_ + realDeltaTime / kEffectInTime, 1.0f);
	}
	else
	{
		effectRate_ = (std::max)(effectRate_ - realDeltaTime / kEffectOutTime, 0.0f);
	}

	if (step_ == Step::None)
	{
		if (!isEnabled_) return;

		if (!isAimDone_ && IsEnemyComing(enemies, player))
		{
			isAimDone_ = true;
			Begin(Step::Aim);
			return;
		}
		if (!isKickDone_ && player.CanKick())
		{
			isKickDone_ = true;
			Begin(Step::Kick);
		}
		return;
	}

	timer_ += realDeltaTime;
	const Input& input = Input::GetInstance();

	switch (step_)
	{
	case Step::Aim:
		//構えたら撃ち方に進む
		if (player.IsAiming())
		{
			GameTime::StopSlow();
			Begin(Step::Shoot);
			return;
		}
		if (timer_ >= kMaxSlowTime)
		{
			End();
			return;
		}
		break;

	case Step::Shoot:
		//撃ったか待ちすぎたら終える
		if ((player.IsAiming() && input.IsTriggered("attack")) || timer_ >= kMaxShootTime)
		{
			End();
		}
		return;

	case Step::Kick:
		//蹴ったか蹴れなくなったら終える
		if (input.IsTriggered("kick") || !player.CanKick() || timer_ >= kMaxSlowTime)
		{
			End();
			return;
		}
		break;

	default:
		break;
	}

	GameTime::StartSlow(kSlowScale, kSlowKeepTime);
}

void FightTutorial::Begin(Step step)
{
	step_ = step;
	startedStep_ = step;
	timer_ = 0.0f;
	if (step == Step::Aim || step == Step::Kick) GameTime::StartSlow(kSlowScale, kSlowKeepTime);
}

void FightTutorial::End()
{
	const bool isSlow = step_ == Step::Aim || step_ == Step::Kick;
	step_ = Step::None;
	isEnded_ = true;
	if (isSlow) GameTime::StopSlow();
}

bool FightTutorial::IsEnemyComing(const std::vector<std::shared_ptr<EnemyBase>>& enemies, const Player& player) const
{
	if (player.IsZombieModel()) return false;

	return std::any_of(enemies.begin(), enemies.end(), [&](const std::shared_ptr<EnemyBase>& pEnemy)
		{
			if (pEnemy->IsDying() || pEnemy->IsBoss() || !pEnemy->IsAlert()) return false;
			return (pEnemy->GetPos() - player.GetPos()).Length() <= kAimTriggerDistance;
		});
}
