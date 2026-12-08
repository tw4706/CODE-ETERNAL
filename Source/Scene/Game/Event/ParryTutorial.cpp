#include "ParryTutorial.h"
#include "Enemy/EnemyBase.h"
#include "Player/Player.h"
#include "GameTime.h"
#include "Input.h"
#include <algorithm>

namespace
{
	//スロー中の時間の倍率(突きの当たりまでが実時間で約2秒になる)
	constexpr float kSlowScale = 0.05f;

	//スローを保つために毎フレーム延ばす時間
	constexpr float kSlowKeepTime = 0.1f;

	//押されなくてもスローを終える時間(実時間)
	constexpr float kMaxWaitTime = 3.0f;

	//この距離より近い敵の突きだけを対象にする
	constexpr float kTriggerDistance = 400.0f;

	//スローにする回数の上限(押せたらそこで終わり)
	constexpr int kMaxTryCount = 2;

	//画面の演出が出る・消える時間
	constexpr float kEffectInTime = 0.15f;
	constexpr float kEffectOutTime = 0.3f;
}

void ParryTutorial::Update(const std::vector<std::shared_ptr<EnemyBase>>& enemies, const Player& player, float realDeltaTime)
{
	isStarted_ = false;
	isEnded_ = false;

	//今突いている敵を集め、前のフレームの分と入れ替える
	std::vector<std::weak_ptr<EnemyBase>> prevThrusting = std::move(thrusting_);
	thrusting_.clear();
	for (const auto& pEnemy : enemies)
	{
		if (pEnemy->IsDying()) continue;
		if (pEnemy->GetAnimationState() != Animation::AnimationState::Thrust) continue;
		thrusting_.push_back(pEnemy);
	}

	if (!isActive_)
	{
		effectRate_ = (std::max)(effectRate_ - realDeltaTime / kEffectOutTime, 0.0f);
		if (!isEnabled_ || tryCount_ >= kMaxTryCount) return;

		//近くの敵の突きが出始めたらスローにする
		for (const auto& pWeak : thrusting_)
		{
			auto pEnemy = pWeak.lock();
			if (!pEnemy) continue;
			const bool wasThrusting = std::any_of(prevThrusting.begin(), prevThrusting.end(),
				[&](const std::weak_ptr<EnemyBase>& pPrev) { return pPrev.lock() == pEnemy; });
			if (wasThrusting) continue;
			if ((pEnemy->GetPos() - player.GetPos()).Length() > kTriggerDistance) continue;

			isActive_ = true;
			isStarted_ = true;
			timer_ = 0.0f;
			tryCount_++;
			pTarget_ = pEnemy;
			GameTime::StartSlow(kSlowScale, kSlowKeepTime);
			return;
		}
		return;
	}

	timer_ += realDeltaTime;
	effectRate_ = (std::min)(effectRate_ + realDeltaTime / kEffectInTime, 1.0f);

	//押せたらもう出さない
	if (Input::GetInstance().IsTriggered("parry"))
	{
		tryCount_ = kMaxTryCount;
		End();
		return;
	}

	//突きが終わった・敵がいなくなった・待ちすぎたら戻す
	auto pTarget = pTarget_.lock();
	const bool isThrusting = pTarget && !pTarget->IsDying() && pTarget->GetAnimationState() == Animation::AnimationState::Thrust;
	if (!isThrusting || timer_ >= kMaxWaitTime)
	{
		End();
		return;
	}

	GameTime::StartSlow(kSlowScale, kSlowKeepTime);
}

void ParryTutorial::End()
{
	isActive_ = false;
	isEnded_ = true;
	pTarget_.reset();
	GameTime::StopSlow();
}
