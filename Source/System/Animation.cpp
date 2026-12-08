#include "Animation.h"
#include<Dxlib.h>
#include <cmath>
#include <algorithm>

namespace
{
	//アニメーションの進むスピード
	constexpr float kAnimationSpeed = 30.0f;

	//アニメーションを切り替えるのにかける時間
	constexpr float kBlendDuration = 0.2f;

	//切り替え途中の古いモーションを残しておく最大数
	constexpr size_t kMaxFadingMotions = 4;

	//方向ブレンドの重みを目標に近づける速さ
	constexpr float kDirWeightLerpSpeed = 10.0f;

	//これより短い入力は向きが不安定なので方向を更新しない
	constexpr float kMinDirLengthSq = 0.0001f;

	//方向の番号
	constexpr int kForward = 0;
	constexpr int kBack = 1;
	constexpr int kLeft = 2;
	constexpr int kRight = 3;
}

Animation::Animation() :
	modelHandle_(-1),
	blendDuration_(kBlendDuration)
{
}

Animation::~Animation()
{
}

void Animation::Init(int modelHandle)
{
	modelHandle_ = modelHandle;
	blendDuration_ = kBlendDuration;
}

void Animation::Update(float deltaTime)
{
	if (currentMotion_.clips.empty()) return;

	//blendDuration_かけて新しいモーションの割合を0から1にする
	float fadeStep = (blendDuration_ > 0.0f) ? deltaTime / blendDuration_ : 1.0f;

	//新しいモーションの割合を進める
	currentMotion_.fadeWeight = (std::min)(currentMotion_.fadeWeight + fadeStep, 1.0f);

	//切り替えが終わったら古いモーションはすべて外す
	if (currentMotion_.fadeWeight >= 1.0f)
	{
		for (auto& motion : fadingMotions_)
		{
			DetachMotion(motion);
		}
		fadingMotions_.clear();
	}

	//方向ブレンドの重みと再生時間を進める
	UpdateDirWeights(currentMotion_, deltaTime);
	AdvanceTime(currentMotion_, deltaTime);
	for (auto& motion : fadingMotions_)
	{
		AdvanceTime(motion, deltaTime);
	}

	//各アニメーションの重みをモデルに反映
	ApplyBlendRates();
}

void Animation::ChangeState(AnimationState state, const std::wstring& animName)
{
	//stateとアニメーション名がどちらも同じ場合は何もしない
	if (currentMotion_.state == state && !currentMotion_.clips.empty() && !currentMotion_.isBlendSet && currentMotion_.name == animName)
	{
		return;
	}

	//animNameで受け取ったアニメーション名を使用する
	int animIndex = MV1GetAnimIndex(modelHandle_, animName.c_str());
	if (animIndex == -1) return;

	Motion next;
	next.state = state;
	next.name = animName;
	DecidePlaySettings(state, next.speed, next.isLoop);

	Clip clip;
	clip.animIndex = animIndex;
	next.clips.push_back(clip);

	StartMotion(std::move(next));
}

void Animation::ChangeState(AnimationState state)
{
	//方向ブレンドとして登録されている場合
	auto blendIt = blendSets_.find(state);
	if (blendIt != blendSets_.end())
	{
		//同じ方向ブレンドを再生中なら何もしない
		if (currentMotion_.state == state && currentMotion_.isBlendSet && !currentMotion_.clips.empty()) return;

		const BlendSet& blendSet = blendIt->second;

		Motion next;
		next.state = state;
		next.name = blendSet.names[kForward];
		next.isBlendSet = true;
		DecidePlaySettings(state, next.speed, next.isLoop);

		for (int dir = 0; dir < kDirNum; ++dir)
		{
			int animIndex = MV1GetAnimIndex(modelHandle_, blendSet.names[dir].c_str());
			if (animIndex == -1) continue;

			//同じアニメーションが別の方向に登録済みならそれを使い回す
			auto sameIt = std::find_if(next.clips.begin(), next.clips.end(),
				[animIndex](const Clip& clip) { return clip.animIndex == animIndex; });
			if (sameIt != next.clips.end())
			{
				next.dirToClip[dir] = static_cast<int>(sameIt - next.clips.begin());
				continue;
			}

			Clip clip;
			clip.animIndex = animIndex;
			next.clips.push_back(clip);
			next.dirToClip[dir] = static_cast<int>(next.clips.size()) - 1;
		}

		if (next.clips.empty()) return;

		StartMotion(std::move(next));
		return;
	}

	//単体のアニメーションとして登録されている場合
	auto it = animNames_.find(state);
	if (it == animNames_.end())
	{
		return;
	}

	//登録したアニメーション名を使用してもともとのChangeStateを呼ぶ
	ChangeState(state, it->second);
}

void Animation::RegisterAnimName(AnimationState state, const std::wstring& animName)
{
	animNames_[state] = animName;
}

void Animation::RegisterBlendSet(AnimationState state, const std::wstring& forward, const std::wstring& back,
	const std::wstring& left, const std::wstring& right)
{
	BlendSet blendSet;
	blendSet.names[kForward] = forward;
	blendSet.names[kBack] = back;
	blendSet.names[kLeft] = left;
	blendSet.names[kRight] = right;
	blendSets_[state] = blendSet;
}

void Animation::SetBlendDirection(const Vector3& localDir)
{
	if (!currentMotion_.isBlendSet) return;

	//水平方向の長さが短い時は向きが不安定なので更新しない
	float lengthSq = localDir.x * localDir.x + localDir.z * localDir.z;
	if (lengthSq < kMinDirLengthSq) return;

	float length = std::sqrt(lengthSq);
	float x = localDir.x / length;
	float z = localDir.z / length;

	//各方向の成分を重みにする
	std::array<float, kDirNum> weights = {};
	weights[kForward] = (std::max)(z, 0.0f);
	weights[kBack] = (std::max)(-z, 0.0f);
	weights[kLeft] = (std::max)(-x, 0.0f);
	weights[kRight] = (std::max)(x, 0.0f);

	//合計が1になるように正規化
	float sum = 0.0f;
	for (float weight : weights) sum += weight;
	for (float& weight : weights) weight /= sum;

	currentMotion_.targetDirWeights = weights;

	//最初の1回は補間せずにそのまま使う
	if (!currentMotion_.hasDirection)
	{
		currentMotion_.dirWeights = weights;
		currentMotion_.hasDirection = true;
	}
}

float Animation::GetProgress() const
{
	if (currentMotion_.clips.empty()) return 0.0f;

	//方向ブレンドの再生時間はそのまま割合
	if (currentMotion_.isBlendSet) return currentMotion_.time;

	float totalTime = currentMotion_.clips.front().totalTime;
	return (totalTime > 0.0f) ? currentMotion_.time / totalTime : 0.0f;
}

void Animation::SetProgress(float progress)
{
	if (currentMotion_.clips.empty()) return;

	currentMotion_.time = currentMotion_.isBlendSet ? progress : progress * currentMotion_.clips.front().totalTime;

	//再生位置をすぐに反映する
	AdvanceTime(currentMotion_, 0.0f);
}

float Animation::GetBlendDirWeight(BlendDir dir) const
{
	//方向ブレンドでなければ前を向いているのと同じ扱いにする
	if (!currentMotion_.isBlendSet) return (dir == BlendDir::Forward) ? 1.0f : 0.0f;

	return currentMotion_.dirWeights[static_cast<int>(dir)];
}

void Animation::StartMotion(Motion&& next)
{
	//アニメーションをアタッチ
	for (auto& clip : next.clips)
	{
		clip.attach = MV1AttachAnim(modelHandle_, clip.animIndex);
		clip.totalTime = MV1GetAttachAnimTotalTime(modelHandle_, clip.attach);
	}

	//今見えている姿勢の割合を保ったまま、今のモーションを古いモーションの仲間に入れる
	if (!currentMotion_.clips.empty())
	{
		if (currentMotion_.state == Animation::AnimationState::Spawn)
		{
			//出現アニメーションからはブレンドせずに切り替える
			DetachMotion(currentMotion_);
		}
		else
		{
			float currentShare = fadingMotions_.empty() ? 1.0f : currentMotion_.fadeWeight;
			for (auto& motion : fadingMotions_)
			{
				motion.fadeWeight *= (1.0f - currentShare);
			}
			currentMotion_.fadeWeight = currentShare;
			fadingMotions_.push_back(std::move(currentMotion_));
		}
	}

	//古いモーションが多すぎる場合は割合が小さいものから外す
	while (fadingMotions_.size() > kMaxFadingMotions)
	{
		auto minIt = std::min_element(fadingMotions_.begin(), fadingMotions_.end(),
			[](const Motion& a, const Motion& b) { return a.fadeWeight < b.fadeWeight; });
		DetachMotion(*minIt);
		fadingMotions_.erase(minIt);
	}

	//古いモーションの割合の合計を1にそろえる
	float shareSum = 0.0f;
	for (const auto& motion : fadingMotions_)
	{
		shareSum += motion.fadeWeight;
	}
	if (shareSum > 0.0f)
	{
		for (auto& motion : fadingMotions_)
		{
			motion.fadeWeight /= shareSum;
		}
	}

	//フェードアウト中のものがなければ最初から重み1で再生
	next.fadeWeight = fadingMotions_.empty() ? 1.0f : 0.0f;
	currentMotion_ = std::move(next);

	//再生位置と重みをすぐに反映する
	AdvanceTime(currentMotion_, 0.0f);
	ApplyBlendRates();
}

void Animation::DecidePlaySettings(AnimationState state, float& speed, bool& isLoop) const
{
	isLoop = true;
	speed = kAnimationSpeed;

	if (state == Animation::AnimationState::Spawn || state == Animation::AnimationState::Death ||
		state == AnimationState::Charge || state == AnimationState::Thrust ||
		state == AnimationState::Damage || state == AnimationState::Stiffness ||
		state == AnimationState::Recover || state == AnimationState::GrabbedStart ||
		state == Animation::AnimationState::Attack || state == Animation::AnimationState::Damage ||
		state == Animation::AnimationState::Parry || state == Animation::AnimationState::Reload ||
		state == Animation::AnimationState::Stagger || state == Animation::AnimationState::Kick ||
		state == Animation::AnimationState::WalkReload || state == Animation::AnimationState::EnemyAttack ||
		state == Animation::AnimationState::KnifeAttack1 || state == Animation::AnimationState::KnifeAttack2 ||
		state==Animation::AnimationState::Down|| state == Animation::AnimationState::DownHit || state == Animation::AnimationState::GetUp ||
		state == Animation::AnimationState::PlayerFinish || state == Animation::AnimationState::ClawAttack ||
		state == AnimationState::GrabbedKnifeCounter || state == AnimationState::ShakeOff ||
		state == AnimationState::Scream || state == AnimationState::Parried ||
		state == AnimationState::BossGrabLift ||
		state == AnimationState::BossGrabThrow || state == AnimationState::ThrownGetUp ||
		state == AnimationState::BossLand || state == AnimationState::BossJumpLand ||
		state == AnimationState::Knockback ||
		state == AnimationState::KnockbackGetUp)
	{
		isLoop = false;
	}
}

void Animation::AdvanceTime(Motion& motion, float deltaTime)
{
	if (motion.clips.empty()) return;

	//方向ブレンドの場合
	if (motion.isBlendSet)
	{
		//重みで平均した1周の長さで位相を進める
		std::vector<float> weights = CalcClipWeights(motion);
		float cycleTime = 0.0f;
		for (size_t i = 0; i < motion.clips.size(); ++i)
		{
			cycleTime += motion.clips[i].totalTime * weights[i];
		}

		if (cycleTime > 0.0f)
		{
			motion.time += deltaTime * motion.speed / cycleTime;

			if (motion.time >= 1.0f)
			{
				if (motion.isLoop)
				{
					motion.time -= std::floor(motion.time);
				}
				else
				{
					motion.time = 1.0f;
					motion.isEnd = true;
				}
			}
		}

		//全てのアニメーションを同じ位相の時間にする
		for (const auto& clip : motion.clips)
		{
			MV1SetAttachAnimTime(modelHandle_, clip.attach, motion.time * clip.totalTime);
		}
		return;
	}

	//単体のアニメーションの場合
	const Clip& clip = motion.clips.front();
	motion.time += deltaTime * motion.speed;

	if (clip.totalTime > 0.0f && motion.time > clip.totalTime)
	{
		if (motion.isLoop)
		{
			//トータルタイムを超えたらfmodで余りを求めてループさせる
			motion.time = std::fmod(motion.time, clip.totalTime);
		}
		else
		{
			//トータルタイムで止める
			motion.time = clip.totalTime;
			motion.isEnd = true;
		}
	}

	MV1SetAttachAnimTime(modelHandle_, clip.attach, motion.time);
}

void Animation::UpdateDirWeights(Motion& motion, float deltaTime)
{
	if (!motion.isBlendSet) return;

	//目標の重みへ少しずつ近づける
	float rate = (std::min)(deltaTime * kDirWeightLerpSpeed, 1.0f);
	for (int dir = 0; dir < kDirNum; ++dir)
	{
		motion.dirWeights[dir] += (motion.targetDirWeights[dir] - motion.dirWeights[dir]) * rate;
	}
}

void Animation::ApplyBlendRates()
{
	//新しいモーションの割合
	float currentRate = fadingMotions_.empty() ? 1.0f : currentMotion_.fadeWeight;

	//各モーションのアニメーションの重みをモデルに反映するラムダ式
	auto apply = [this](const Motion& motion, float motionRate)
		{
			//各アニメーションの重みを計算する
			std::vector<float> weights = CalcClipWeights(motion);
			for (size_t i = 0; i < motion.clips.size(); ++i)
			{
				MV1SetAttachAnimBlendRate(modelHandle_, motion.clips[i].attach, motionRate * weights[i]);
			}
		};

	//新しいモーションとの合計が1になるように、古いモーションは残りの割合を分け合う
	apply(currentMotion_, currentRate);
	for (const auto& motion : fadingMotions_)
	{
		apply(motion, motion.fadeWeight * (1.0f - currentRate));
	}
}

void Animation::DetachMotion(Motion& motion)
{
	//アタッチしているアニメーションをすべて外す
	for (const auto& clip : motion.clips)
	{
		if (clip.attach != -1)
		{
			MV1DetachAnim(modelHandle_, clip.attach);
		}
	}
	motion.clips.clear();
}

std::vector<float> Animation::CalcClipWeights(const Motion& motion) const
{
	//各アニメーションの重みを計算する(アニメーションの割合)
	std::vector<float> weights(motion.clips.size(), 0.0f);
	if (weights.empty()) return weights;

	//単体のアニメーションは常に重み1
	if (!motion.isBlendSet)
	{
		weights[0] = 1.0f;
		return weights;
	}

	//方向ごとの重みを対応するアニメーションに足す
	float sum = 0.0f;
	for (int dir = 0; dir < kDirNum; ++dir)
	{
		//その方向のアニメーションが登録されていない場合は無視する
		int clipIndex = motion.dirToClip[dir];
		if (clipIndex < 0) continue;

		//その方向の重みを足す
		sum += motion.dirWeights[dir];
		weights[clipIndex] += motion.dirWeights[dir];
	}

	//アニメーションがない方向の分を補うので全方向の合計が1になるように正規化
	if (sum > 0.0f)
	{
		for (float& weight : weights) weight /= sum;
	}
	else
	{
		weights[0] = 1.0f;
	}
	return weights;
}
