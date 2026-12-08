#include "EnemyBase.h"
#include "Angle.h"
#include "Game.h"
#include "imgui.h"
#include "DebugGui.h"
#include "NavMesh.h"
#include "GameTime.h"
#include "Easing.h"
#include "NoiseBoard.h"
#include "SoundManager.h"
#include "Player/Player.h"
#include "BehaviorTree/BTTask.h"
#include "BehaviorTree/BTSelector.h"
#include "BehaviorTree/BTSequence.h"
#include "Enemy/State/EnemyStateIdle.h"
#include "Enemy/State/EnemyStateChase.h"
#include "Enemy/State/EnemyStateAttack.h"
#include "Enemy/State/EnemyStateCaution.h"
#include "Enemy/State/EnemyStatePatrol.h"
#include "Enemy/State/EnemyStateDeath.h"
#include "Enemy/State/EnemyStateDamage.h"
#include "Enemy/State/EnemyStateStagger.h"
#include "Enemy/State/EnemyStateBite.h"
#include "Enemy/State/EnemyStateKnockback.h"
#include "Enemy/State/EnemyStateParried.h"
#include "Enemy/State/EnemyStateHear.h"
#include "Enemy/State/EnemyStateWait.h"
#include "DebugRenderer.h"
#include "Enemy/EnemyAttackManager.h"
#include <cfloat>
#include <DxLib.h>
#include <cassert>
#include <algorithm>
#include <cstring>
#include <typeinfo>

namespace
{
	//噛みつき中の、プレイヤーの首から敵の頭までの水平距離
	constexpr float kBiteHeadDistance = 25.0f;

	//振りほどかれたときのノックバックの初速と滑る時間
	constexpr float kKnockbackSpeed = 400.0f;
	constexpr float kKnockbackTime = 0.4f;

	//壁越しに届く割合
	constexpr float kWallRate = 0.5f;

	//はじかれ状態を続ける最大の時間
	constexpr float kParriedMaxTime = 1.5f;

	//噛みつき中に描画位置を上下にずらせる範囲
	constexpr float kBiteMaxLift = 40.0f;
	constexpr float kBiteMinLift = -20.0f;

	//目標に寄せる時間
	constexpr float kBiteLiftTime = 0.3f;

	//目標から離す時間
	constexpr float kBiteLiftBackTime = 0.5f;

	//音を探す強さ
	constexpr float kSeachThreshold = 0.5f;

	//聞いた位置のずれ
	//割合、このくらいの割合の位置を見ますって感じ
	constexpr float kHeardPosRate = 0.15f;

	//聞いた位置ずれの最大の距離
	constexpr float kHeardPosMax = 300.0f;

	//見つけた瞬間の「！」を出す時間と、出始めに大きくする割合と時間
	constexpr float kAlertMarkerTime = 1.2f;
	constexpr float kAlertMarkerPopScale = 0.6f;
	constexpr float kAlertMarkerPopTime = 0.15f;

	//「！」を消し始める残り時間
	constexpr float kAlertMarkerFadeTime = 0.3f;

	//「！」を出す頭からの高さ
	constexpr float kAlertMarkerHeight = 45.0f;

	//「！」の棒の幅と高さ、点の半径、棒と点の間、ふちの太さ
	constexpr float kAlertBarWidth = 8.0f;
	constexpr float kAlertBarHeight = 22.0f;
	constexpr float kAlertDotRadius = 4.5f;
	constexpr float kAlertDotSpace = 4.0f;
	constexpr float kAlertOutline = 2.0f;

	//気づきかけているときの！の中身の濃さ
	constexpr int kAlertBackAlpha = 140;

#ifdef _DEBUG
	//デバッグ時の視野角の高さ
	constexpr float kViewDebugHeight = 50.0f;

	//プレイヤーが見えているときの文字の色
	const ImVec4 kSeePlayerTextColor = { 1.0f, 0.3f, 0.3f, 1.0f };

	/// <summary>
	/// boolを表示用の文字列にする
	/// </summary>
	const char* BoolToText(bool value)
	{
		return value ? "true" : "false";
	}

	/// <summary>
	/// 音の種類を表示用の文字列にする
	/// </summary>
	const char* ToNoiseName(NoiseBoard::NoiseType type)
	{
		switch (type)
		{
		case NoiseBoard::NoiseType::Footstep:	return "Footstep";
		case NoiseBoard::NoiseType::Gunshot:	return "Gunshot";
		default:								return "Action";
		}
	}

	/// <summary>
	/// 表の1行の項目名を書いて、値の列に移る
	/// </summary>
	/// <param name="label">項目名</param>
	void BeginDebugRow(const char* label)
	{
		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::TextUnformatted(label);
		ImGui::TableNextColumn();
	}

	//視界のデバッグ表示で、弧を何本の線に分けて描くか
	constexpr int kViewDebugArcDivision = 12;

	//追跡範囲のデバッグ表示で、球を何分割して描くか
	constexpr int kChaseDebugSphereDivision = 16;

	//巡回ポイントのデバッグ表示の球の半径と分割数
	constexpr float kPatrolDebugRadius = 15.0f;
	constexpr int kPatrolDebugDivision = 8;

	//経路のデバッグ表示で、床に埋もれないように持ち上げる高さ
	constexpr float kPathDebugHeight = 5.0f;

	/// <summary>
	/// Y軸の角度から、水平方向の向きベクトルを求める
	/// </summary>
	/// <param name="angleRad">角度(ラジアン)</param>
	/// <returns>向きベクトル(長さ1、Y成分は0)</returns>
	Vector3 AngleToDir(float angleRad)
	{
		return { -sinf(angleRad), 0.0f, -cosf(angleRad) };
	}
#endif
}

EnemyBase::EnemyBase()
{
	blackboard_.pSelf = this;
}

EnemyBase::~EnemyBase()
{
}

void EnemyBase::Init()
{
	//攻撃コライダーの設定
	attackHitStartTime_ = param_.attackHitStartFrame;
	attackHitEndTime_ = param_.attackHitEndFrame;
	attackColliderRadius_ = param_.attackColliderRadius;
	attackColliderForward_ = param_.attackColliderForward;
	attackColliderHeight_ = param_.attackColliderHeight;

	//攻撃コライダーの作成
	CreateAttackCollider();

	//部位ごとの当たり判定の作成
	hitBoxes_.Create(*this, model_, param_.headColliderRadius, param_.hitBoxScale);
	neckFrame_ = hitBoxes_.GetNeckFrame();

	//重力の適用
	pMoveComponent_->SetUseGravity(true);

	//ビヘイビアツリーの作成
	BuildBehaviorTree();
}

void EnemyBase::SetHidden(bool isHidden)
{
	isHidden_ = isHidden;

	//隠している間は落ちないようにする
	pMoveComponent_->SetUseGravity(!isHidden);
	pMoveComponent_->SetVelocity(Vector3());
}

void EnemyBase::UpdateAnimationOnly()
{
	GetCurrentAnimation().Update(GameTime::GetDeltaTime());
}

void EnemyBase::Update()
{
	if (IsDead()) return;

	//隠している間は当たり判定を切って何もしない
	if (isHidden_)
	{
		hitBoxes_.Update(model_.GetHandle(), false);
		return;
	}

	float deltaTime = GameTime::GetDeltaTime();

	//死亡演出中はステートの更新やBTの実行をしない
	if (!IsDying())
	{
		UpdateBlackboard(deltaTime);

		//気づいていない状態の適用
		ApplyDormant();

		//デバッグ用の怠惰状態の適用
		ApplyDebugIdle(deltaTime);

		//ビヘイビアツリーの実行
		if (pRootNode_)
		{
			pRootNode_->Execute(blackboard_);
		}

		//うめき声の更新
		UpdateGroan(deltaTime);
	}

	//BTが選んだステートの実行
	UpdateState();

	//アニメーションの更新
	animation_.Update(deltaTime);

	//噛みつき中の描画位置のずれの更新
	UpdateBiteOffset();

	//攻撃コライダーの更新
	UpdateAttackCollider();

	//部位ごとの当たり判定の更新
	hitBoxes_.Update(model_.GetHandle(), !IsDying());
}

bool EnemyBase::IsHeadCollider(const Collider* pCollider) const
{
	return hitBoxes_.IsHead(pCollider);
}

Vector3 EnemyBase::GetHeadPos() const
{
	if (!hitBoxes_.HasHead()) return GetPos();

	return hitBoxes_.GetHeadPos();
}

Vector3 EnemyBase::GetNeckPos() const
{
	if (neckFrame_ == -1) return GetHeadPos();

	return MV1GetFramePosition(model_.GetHandle(), neckFrame_);
}

void EnemyBase::UpdateBiteOffset()
{
	//通常のずれ(足が埋まらないようにモデルを上げるだけ)
	Vector3 targetOffset = { 0.0f,param_.modelOffsetY,0.0f };

	//自分がプレイヤーを掴んでいる間だけずらす
	auto pPlayer = blackboard_.targetPlayer.lock();
	const int headFrame = hitBoxes_.GetHeadFrame();

	//掴んでいるかどうかの判定
	const bool isGrab = pPlayer && pPlayer->GetGrabber().get() == this;

	//掴んでいれば増やす、そうでなければ減らす
	if (isGrab)
	{
		biteRate_ += GameTime::GetDeltaTime() / kBiteLiftTime;
	}
	else
	{
		biteRate_ -= GameTime::GetDeltaTime() / kBiteLiftBackTime;
	}
	biteRate_ = std::clamp(biteRate_, 0.0f, 1.0f);

	//戻り切ったら噛みつき中のずれも通常に戻す
	if (biteRate_ <= 0.0f)
	{
		biteOffset_ = targetOffset;
	}

	//ボスは手で掴んで持ち上げるので頭は寄せない
	if (!IsBoss() && isGrab && headFrame != -1)
	{
		//今の頭の位置(前のフレームで足したずれは除く)
		Vector3 head = Vector3(MV1GetFramePosition(model_.GetHandle(), headFrame)) - drawOffset_;

		//プレイヤーから敵への水平な向き
		Vector3 dir = GetPos() - pPlayer->GetPos();
		dir.y = 0.0f;

		if (dir.LengthSq() > 0.0001f)
		{
			//頭をプレイヤーの首の正面に置くためのずれ
			Vector3 goal = pPlayer->GetNeckPos() + dir.Normalize() * kBiteHeadDistance;
			biteOffset_ = goal - head;

			//上下にずらす量を範囲内に収める
			biteOffset_.y = std::clamp(biteOffset_.y, kBiteMinLift, kBiteMaxLift);
		}
	}

	//掴み始めと離したときに急に動かないよう、イージングをかけて補間する
	const float rate = Easing::InOutCubic(biteRate_);
	drawOffset_ = Vector3::Lerp(targetOffset, biteOffset_, rate);

	//溶けた分だけ床に沈める
	drawOffset_.y -= meltSink_;
}

void EnemyBase::SetMelt(float darkRate, float sinkDepth, float fadeRate)
{
	//真っ黒にはせず少しだけ色を残す
	constexpr float kMinBrightness = 0.04f;
	model_.SetBrightness(1.0f - darkRate * (1.0f - kMinBrightness));
	model_.SetOpacity(1.0f - fadeRate);
	meltSink_ = sinkDepth;
}

void EnemyBase::OnDamage(int damage)
{
	const bool wasAlive = !IsDead() && !IsDying();

	Character::OnDamage(damage);

	//このダメージで倒れたら倒され方を覚える
	if (wasAlive && (IsDead() || IsDying())) killType_ = nextHitType_;
	nextHitType_ = HitType::Other;

	//倒れた場合は気付く必要がない
	if (IsDying()) return;

	//撃たれたらすぐ発見済みにして、撃ってきたプレイヤーの位置を覚える
	blackboard_.detectGauge = 1.0f;
	blackboard_.isAlert = true;
	blackboard_.isDamaged_ = true;
	blackboard_.lostSightPlayerTime = 0.0f;
	if (auto pPlayer = blackboard_.targetPlayer.lock())
	{
		blackboard_.lastKnownPlayerPos = pPlayer->GetPos();
	}
}

void EnemyBase::Stagger()
{
	//倒れている場合は怯まない
	if (IsDying()) return;

	//次のビヘイビアツリーの実行で怯みステートに切り替わる
	blackboard_.isStaggered = true;

	//ヘッドショットの場合は通常のダメージアニメーションは行わないようにする
	blackboard_.isDamaged_ = false;
}

void EnemyBase::Knockback(const Vector3& fromPos)
{
	//倒れている場合はノックバックしない
	if (IsDying()) return;

	SetKnockbackParam(fromPos, kKnockbackSpeed, kKnockbackTime);

	//次のビヘイビアツリーの実行でノックバックステートに切り替わる
	blackboard_.isKnockedBack = true;

	//通常のダメージアニメーションは行わないようにする
	blackboard_.isDamaged_ = false;
}

void EnemyBase::OnKicked(const Vector3& kickPos, float speed, float time)
{
	//倒れた敵は飛ばさない
	if (IsDying()) return;

	SetKnockbackParam(kickPos, speed, time);

	//怯みを終わらせてノックバックさせる
	OnStaggerEnd();
	blackboard_.isKnockedBack = true;
	blackboard_.isDamaged_ = false;
}

void EnemyBase::SetKnockbackParam(const Vector3& pushPos, float speed, float time)
{
	//押し出す元から自分への水平な向き
	Vector3 dir = GetPos() - pushPos;
	dir.y = 0.0f;
	knockbackDir_ = (dir.LengthSq() > 0.0001f) ? dir.Normalize() : GetForwardVec() * -1.0f;

	knockbackSpeed_ = speed;
	knockbackTime_ = time;
}

void EnemyBase::UpdateGroan(float deltaTime)
{
	if (param_.groanIntervalMax <= 0.0f) return;

	//次のうめき声までの時間を最短から最長の間で決める
	const auto nextInterval = [this]()
		{
			const float rate = GetRand(1000) / 1000.0f;
			return param_.groanIntervalMin + (param_.groanIntervalMax - param_.groanIntervalMin) * rate;
		};

	//最初は間隔を決めるだけ
	if (groanTimer_ < 0.0f)
	{
		groanTimer_ = nextInterval();
		return;
	}

	groanTimer_ -= deltaTime;
	if (groanTimer_ > 0.0f) return;

	SoundManager::GetInstance().PlaySe3D(SoundManager::SeType::ZombieVoice, GetHeadPos());
	groanTimer_ = nextInterval();
}

Vector3 EnemyBase::GuessNoisePos(const Vector3& hearPos) const
{
	//音までの距離が遠いほど大きくずれる
	const float distance = (hearPos - GetPos()).Length();
	const float errorMax = (std::min)(distance * kHeardPosRate, kHeardPosMax);

	//横の向きと長さをランダムに決定
	const float angle = GetRand(1000) / 1000.0f * DX_TWO_PI_F;
	const float length = GetRand(1000) / 1000.0f * errorMax;

	//高さは変えない最終的な聞こえた位置
	auto finalHearPos = hearPos + Vector3(std::cos(angle), 0.0f, std::sin(angle)) * length;

	//ナビメッシュがあるかつその地点が歩けない場合は聞こえた位置まで行く
	if (navMesh_ && navMesh_->FindPolygonId(finalHearPos) == -1)return hearPos;

	return finalHearPos;
}

void EnemyBase::Hear(const std::vector<NoiseBoard::Noise>& noises)
{
	//前のフレームに聞いた音は消す
	blackboard_.heardStrength = 0.0f;

	//死にかけや隠れている間、気づかない間は聞かない
	if (IsDying() || IsHidden() || isDormant_) return;

	for (const auto& noise : noises)
	{
		//音までの距離
		const float distance = (noise.pos - GetPos()).Length();

		//音の届く距離
		float radius = noise.radius * param_.hearingRate;

		//壁を調べる前に届かない音を外す
		if (distance >= radius) continue;

		//壁越しなら半分しか届かない
		if (!HasLineOfSight(GetPos(), noise.pos)) radius *= kWallRate;

		//聞こえた強さ
		//1 - 距離 / 届く距離で強さを求める
		const float strength = 1 - distance / radius;
		if (strength <= 0.0f) continue;

		//一番強い音だけ残す
		if (strength > blackboard_.heardStrength)
		{
			blackboard_.heardPos = noise.pos;
			blackboard_.heardStrength = strength;
			blackboard_.heardType = noise.type;
		}
	}

	//音への反応
	ReactNoise();
}

void EnemyBase::ReactNoise()
{
	//聞いていない場合は何もしない
	if (blackboard_.heardStrength <= 0.0f)return;

	//追跡中なら何もしない
	if (blackboard_.isAlert)return;

	if (blackboard_.heardType == NoiseBoard::NoiseType::Gunshot)
	{
		blackboard_.lastKnownPlayerPos = GuessNoisePos(blackboard_.heardPos);
		blackboard_.isSearching = true;
		blackboard_.detectGauge = (std::max)(blackboard_.detectGauge, param_.detectGaugeAfterLost);
		blackboard_.hearTurnTime = param_.searchTurnTime;
	}
	else if (blackboard_.heardStrength >= kSeachThreshold)
	{
		blackboard_.lastKnownPlayerPos = GuessNoisePos(blackboard_.heardPos);
		blackboard_.isSearching = true;
		blackboard_.hearTurnTime = param_.searchTurnTime;
	}
	else
	{
		//音を無視する時間が残っていたら何もしない
		if (blackboard_.hearCoolDownTime > 0.0f) return;

		blackboard_.hearTurnTime = param_.hearTurnTime;
		blackboard_.detectGauge += param_.hearGaugeAdd;
		blackboard_.hearCoolDownTime = param_.hearCooldown;
	}
}

void EnemyBase::Draw()
{
	if (isHidden_) return;

	//モデルの描画
	Character::Draw();

#ifdef _DEBUG
	//デバッグ描画
	DebugRenderer& debug = DebugRenderer::GetInstance();

	//プレイヤーが見えているときは赤、見えていないときは緑
	const unsigned int seePlayerColor = blackboard_.canSeePlayer ? GetColor(255, 0, 0) : GetColor(0, 255, 0);

	Vector3 start = GetPos();
	start.y += kViewDebugHeight;
	Vector3 forward = GetForwardVec();

	debug.Line(start, start + forward * param_.viewRange, seePlayerColor, DebugCategory::EnemyView);

	//視野角の半分
	float halfAngleRad = DegToRad(param_.viewAngle * 0.5f);

	//視界の左右の端の方向
	Vector3 leftDir = AngleToDir(rotate_.y + halfAngleRad);
	Vector3 rightDir = AngleToDir(rotate_.y - halfAngleRad);

	//左右の端の線
	debug.Line(start, start + leftDir * param_.viewRange, seePlayerColor, DebugCategory::EnemyView);
	debug.Line(start, start + rightDir * param_.viewRange, seePlayerColor, DebugCategory::EnemyView);

	//視界の弧
	float arcStartRad = rotate_.y - halfAngleRad;					//右端の角度
	float arcWidthRad = halfAngleRad * 2.0f;						//弧全体の幅
	Vector3 prevPoint = start + rightDir * param_.viewRange;		//1つ前の点(最初は右端)

	for (int i = 1; i <= kViewDebugArcDivision; i++)
	{
		float angleRad = arcStartRad + arcWidthRad * static_cast<float>(i) / kViewDebugArcDivision;
		Vector3 point = start + AngleToDir(angleRad) * param_.viewRange;

		debug.Line(prevPoint, point, seePlayerColor, DebugCategory::EnemyView);

		prevPoint = point;
	}

	//追跡中に見えているとみなす範囲の描画
	//追跡中は赤色、追跡していないときは灰色
	bool isChasing = blackboard_.isAlert && blackboard_.lostSightPlayerTime < param_.stopChaseTime;
	const unsigned int chaseColor = isChasing ? seePlayerColor : GetColor(128, 128, 128);
	debug.Sphere(GetPos(), param_.chaseRange, chaseColor, false, DebugCategory::EnemyChase, kChaseDebugSphereDivision);

	//経路の描画
	const auto& path = pathFollower_.GetPath();
	for (int i = 0; i + 1 < static_cast<int>(path.size()); i++)
	{
		Vector3 from = path[i];
		Vector3 to = path[i + 1];
		from.y += kPathDebugHeight;
		to.y += kPathDebugHeight;
		debug.Line(from, to, GetColor(255, 128, 0), DebugCategory::EnemyPath);
	}

	//巡回ポイントの描画
	//今向かっているポイントは黄色、それ以外は水色
	for (int i = 0; i < static_cast<int>(patrolPoints_.size()); i++)
	{
		Vector3 point = patrolPoints_[i];
		point.y += kPathDebugHeight;
		const unsigned int patrolColor = (i == patrolIndex_) ? GetColor(255, 255, 0) : GetColor(0, 200, 255);
		debug.Sphere(point, kPatrolDebugRadius, patrolColor, true, DebugCategory::EnemyPatrol, kPatrolDebugDivision);
	}
#endif
}

void EnemyBase::ApplyDormant()
{
	if (!isDormant_) return;

	blackboard_.isAlert = false;
	blackboard_.canSeePlayer = false;
	blackboard_.detectGauge = 0.0f;
	blackboard_.isScreaming = false;
	blackboard_.isSearching = false;
	blackboard_.hearTurnTime = 0.0f;
}

void EnemyBase::RequestDebugAction()
{
	isDebugActing_ = true;
	isDebugActionStarted_ = false;
	debugActionTimer_ = 0.0f;
}

void EnemyBase::ApplyDebugIdle(float deltaTime)
{
	if (!isDebugIdle_) return;

	constexpr float kDebugActionMaxTime = 15.0f;

	if (isDebugActing_)
	{
		debugActionTimer_ += deltaTime;

		//攻撃や掴みが始まったら覚えておく
		const bool isBusy = blackboard_.isAttacking || blackboard_.isGrabbing || blackboard_.isParried ||
			blackboard_.isKnockedBack || blackboard_.isStaggered;
		if (isBusy) isDebugActionStarted_ = true;

		//終わったか時間切れなら待機に戻す
		if ((isDebugActionStarted_ && !isBusy) || debugActionTimer_ >= kDebugActionMaxTime)
		{
			isDebugActing_ = false;
			OnDebugActionEnd();
		}
		else
		{
			//見つけていて、すぐ攻撃できる状態にする
			blackboard_.isAlert = true;
			blackboard_.detectGauge = 1.0f;
			blackboard_.lostSightPlayerTime = 0.0f;
			blackboard_.isScreaming = false;
			if (!isDebugActionStarted_) blackboard_.attackCooldown = 0.0f;
			if (auto pPlayer = blackboard_.targetPlayer.lock())
			{
				blackboard_.lastKnownPlayerPos = pPlayer->GetPos();
			}
			return;
		}
	}

	//プレイヤーに気づいていない状態にする
	blackboard_.isAlert = false;
	blackboard_.canSeePlayer = false;
	blackboard_.detectGauge = 0.0f;
	blackboard_.isScreaming = false;
	blackboard_.isSearching = false;
}

void EnemyBase::DrawDebugGui()
{
#ifdef _DEBUG
	//待機させて、ボタンを押したときだけ攻撃させる
	ImGui::Checkbox(U8("待機させる"), &isDebugIdle_);
	if (isDebugIdle_)
	{
		ImGui::SameLine();
		ImGui::BeginDisabled(isDebugActing_);
		if (ImGui::Button(U8("攻撃させる")))
		{
			RequestDebugAction();
		}
		ImGui::EndDisabled();
		if (isDebugActing_)
		{
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), U8("攻撃中"));
		}
	}

	if (!ImGui::BeginTable("info", 2)) return;

	ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthFixed);
	ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch);

	BeginDebugRow("HP");
	ImGui::Text("%d / %d", GetHP(), GetMaxHP());

	//プレイヤーが見えているときは赤
	BeginDebugRow("see");
	if (blackboard_.canSeePlayer)
	{
		ImGui::TextColored(kSeePlayerTextColor, "%s", BoolToText(true));
	}
	else
	{
		ImGui::TextUnformatted(BoolToText(false));
	}

	BeginDebugRow("dist");
	ImGui::Text("%.1f", blackboard_.distanceToPlayer);

	BeginDebugRow("lost");
	ImGui::Text("%.1f", blackboard_.lostSightPlayerTime);

	BeginDebugRow("gauge");
	ImGui::ProgressBar(blackboard_.detectGauge, ImVec2(-FLT_MIN, 0.0f));

	BeginDebugRow("alert");
	ImGui::TextUnformatted(BoolToText(blackboard_.isAlert));

	BeginDebugRow("isAttacking");
	ImGui::TextUnformatted(BoolToText(blackboard_.isAttacking));

	BeginDebugRow("cooldown");
	ImGui::Text("%.1f", blackboard_.attackCooldown);

	BeginDebugRow("heard");
	if (blackboard_.heardStrength > 0.0f)
	{
		ImGui::Text("%.2f %s", blackboard_.heardStrength, ToNoiseName(blackboard_.heardType));
	}
	else
	{
		ImGui::TextDisabled("-");
	}

	BeginDebugRow("animTime");
	ImGui::Text("%.1f", GetAnimTime());

	if (auto pPlayer = blackboard_.targetPlayer.lock())
	{
		BeginDebugRow("playerHP");
		ImGui::Text("%d", pPlayer->GetHP());
	}

	ImGui::EndTable();
#endif
}

void EnemyBase::DrawDebugSummaryRow()
{
#ifdef _DEBUG
	ImGui::TableNextRow();

	ImGui::TableNextColumn();
	ImGui::TextUnformatted(debugName_.c_str());

	//今のステートをクラス名で出す(MSVCでは"class EnemyStateChase"になるので、前の部分を除いて"Chase"にする)
	ImGui::TableNextColumn();
	const char* stateName = "-";
	if (pCurrentState_)
	{
		const StateBase& state = *pCurrentState_;
		stateName = typeid(state).name();
		if (std::strncmp(stateName, "class ", 6) == 0) stateName += 6;
		if (std::strncmp(stateName, "EnemyState", 10) == 0) stateName += 10;
	}
	ImGui::TextUnformatted(stateName);

	ImGui::TableNextColumn();
	ImGui::Text("%d / %d", GetHP(), GetMaxHP());

	//プレイヤーが見えているときは赤
	ImGui::TableNextColumn();
	if (blackboard_.canSeePlayer)
	{
		ImGui::TextColored(kSeePlayerTextColor, "%s", BoolToText(true));
	}
	else
	{
		ImGui::TextUnformatted(BoolToText(false));
	}

	ImGui::TableNextColumn();
	ImGui::ProgressBar(blackboard_.detectGauge, ImVec2(-FLT_MIN, 0.0f));

	ImGui::TableNextColumn();
	ImGui::TextUnformatted(BoolToText(blackboard_.isAlert));

	ImGui::TableNextColumn();
	ImGui::TextUnformatted(BoolToText(blackboard_.isAttacking));

	ImGui::TableNextColumn();
	ImGui::Text("%.1f", blackboard_.distanceToPlayer);
#endif
}

void EnemyBase::OnAttackStart()
{
	StartAttackLock();
	StartAttack();
}

void EnemyBase::StartAttackLock()
{
	blackboard_.isAttacking = true;
}

void EnemyBase::OnAttackEnd()
{
	//攻撃中でなければ何もしない
	if (!blackboard_.isAttacking) return;

	//アタックマネージャーがいる場合
	if (attackManager_)
	{
		//攻撃権を返す
		attackManager_->ReleaseAttackOwner(this);
	}

	blackboard_.isAttacking = false;
	blackboard_.attackCooldown = param_.attackCooldown;
	EndAttack();
}

void EnemyBase::RotateToPlayer(bool isImmediate)
{
	Vector3 dir = blackboard_.lastKnownPlayerPos - GetPos();
	dir.y = 0.0f;
	float yaw = DirToYaw(dir);

	if (isImmediate)
	{
		Vector3 rotate = GetRotate();
		rotate.y = yaw;
		SetRotate(rotate);
	}
	else
	{
		UpdateRotate(yaw);
	}
}

void EnemyBase::MoveForward(float speed)
{
	MoveComponent* pMove = GetMoveComponent();
	if (!pMove) return;

	//落下の速度は残して水平方向だけ直接入れる
	Vector3 forward = GetForwardVec();
	Vector3 velocity = pMove->GetVelocity();
	velocity.x = forward.x * speed;
	velocity.z = forward.z * speed;
	pMove->SetVelocity(velocity);
}

void EnemyBase::OnDamageEnd()
{
	//ダメージ中でない場合は何もしない
	if (!blackboard_.isDamaged_)return;

	blackboard_.isDamaged_ = false;
}

void EnemyBase::OnDeath()
{
	isKillNotCounted_ = true;
	ChangeStateTo<EnemyStateDeath>();
}

void EnemyBase::RequestPath(const Vector3& goalPos)
{
	//ナビメッシュがnullptrなら何もしない
	if (navMesh_ == nullptr)return;

	//自分が乗っているポリゴンのId
	int startPolyId = navMesh_->FindPolygonId(GetPos());

	int goalPolyId = navMesh_->FindPolygonId(goalPos);

	//どちらかが-1の場合はreturn
	if (startPolyId == -1 || goalPolyId == -1)return;

	//通過するポリゴンのIdの列
	std::vector<int> polyIds = pathFinder_.FindPath(startPolyId, goalPolyId, navMesh_->GetPolygons());

	if (polyIds.empty())return;

	//曲がり角だけを通る経路
	std::vector<Vector3> path = funnel_.Smooth(GetPos(), goalPos, param_.colliderRadius + 10.0f, polyIds, navMesh_->GetPolygons());

	//先頭は現在地なので除く
	if (path.size() >= 2)
	{
		path.erase(path.begin());
	}

	//経路探索
	pathFollower_.SetPath(path);
}

Vector3 EnemyBase::GetPathTarget()
{
	return pathFollower_.GetCurrentTarget(GetPos());
}

void EnemyBase::MoveToTarget(const Vector3& targetPos)
{
	//時間の取得
	float deltaTime = GameTime::GetDeltaTime();

	//移動コンポーネントの取得
	MoveComponent* pMove = GetMoveComponent();
	if (!pMove) return;

	Vector3 dir = targetPos - GetPos();
	dir.y = 0.0f;
	dir = dir.Normalize();

	//目標への速度
	Vector3 targetVel = dir * GetMoveSpeed();

	//補間の割合のために0.0f～1.0fの間にクランプ
	float lerpRate = deltaTime * param_.moveLerpRate;
	lerpRate = std::clamp(lerpRate, 0.0f, 1.0f);

	//現在の速度
	Vector3 velocity = pMove->GetVelocity();
	Vector3 currentVel = velocity;

	//補間
	currentVel = Vector3::Lerp(currentVel, targetVel, lerpRate);

	currentVel.y = velocity.y;

	//現在の速度を設定
	pMove->SetVelocity(currentVel);

	//水平ベクトル
	Vector3 horizontalVel = Vector3{ currentVel.x,0.0f,currentVel.z };

	//水平ベクトルの長さが1.0f以上の場合
	if (horizontalVel.Length() > 1.0f)
	{
		//進む方向を向く
		UpdateRotate(DirToYaw(currentVel));
	}
}

void EnemyBase::SetPatrolRoute(const std::vector<Vector3>& patrolPoints, EnemyPatrolState patrolState)
{
	patrolPoints_ = patrolPoints;
	patrolState_ = patrolState;

	patrolIndex_ = 0;
	patrolDir_ = 1;
}

Vector3 EnemyBase::GetCurrentPatrolPoint() const
{
	if (patrolPoints_.empty())return GetPos();

	return patrolPoints_[patrolIndex_];
}

void EnemyBase::NextPatrolPoint()
{
	//巡回ルートが空またはポイントが一つしかない場合は何もしない
	if (patrolPoints_.empty() || patrolPoints_.size() <= 1)return;

	switch (patrolState_)
	{
	case EnemyPatrolState::Orbit:
	{
		patrolIndex_++;

		//ポイントが要素数以上になったら
		if (patrolIndex_ >= static_cast<int>(patrolPoints_.size()))
		{
			//0に戻す
			patrolIndex_ = 0;
		}

		break;
	}
	case EnemyPatrolState::Return:
	{
		int nextPatrolIndex = patrolIndex_ + patrolDir_;

		if (nextPatrolIndex < 0 || nextPatrolIndex >= static_cast<int>(patrolPoints_.size()))
		{
			patrolDir_ = -patrolDir_;
		}

		patrolIndex_ += patrolDir_;

		break;
	}
	default:
		break;
	}
}

bool EnemyBase::CountKill()
{
	if (isKillNotCounted_)
	{
		isKillNotCounted_ = false;

		return true;
	}

	return false;
}

void EnemyBase::OnAttackHit(Character& target)
{
	//当てる前にパリィの受付中かどうかを見ておく(当てると受付が終わるため)
	const bool isParried = target.IsParrying();

	//掴まれている場合とそうでない場合で処理を分ける
	if (IsGrab())
	{
		target.OnAttacked(*this);
	}
	else
	{
		target.OnDamage(param_.attackDamage);
	}

	//パリィされたらはじかれる
	if (isParried) OnParried();
}

void EnemyBase::OnParried()
{
	//攻撃判定を消して、はじかれ状態にする
	EndAttack();
	blackboard_.isParried = true;
}

float EnemyBase::GetParriedMaxTime() const
{
	return kParriedMaxTime;
}

void EnemyBase::BuildBehaviorTree()
{
	auto root = std::make_unique<BTSelector>();
	auto chase = std::make_unique<BTSequence>();
	auto attack = std::make_unique<BTSequence>();
	auto caution = std::make_unique<BTSequence>();
	auto patrol = std::make_unique<BTSequence>();

	//ノックバック中は一番優先する
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (!bb.isKnockedBack) return BTStatus::Failure;

			ChangeStateTo<EnemyStateKnockback>();
			return BTStatus::Running;
		}));

	//怯み中
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (!bb.isStaggered) return BTStatus::Failure;

			ChangeStateTo<EnemyStateStagger>();
			return BTStatus::Running;
		}));

	//ダメージ中
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (!bb.isDamaged_) return BTStatus::Failure;

			ChangeStateTo<EnemyStateDamage>();
			return BTStatus::Running;
		}));

	//プレイヤーを掴んでいる間は噛みつき状態のまま(振りほどかれたら怯みが優先される)
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (!bb.isGrabbing) return BTStatus::Failure;

			ChangeStateTo<EnemyStateBite>();
			return BTStatus::Running;
		}));

	//パリィではじかれている間(攻撃より優先して止める)
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (!bb.isParried) return BTStatus::Failure;

			ChangeStateTo<EnemyStateParried>();
			return BTStatus::Running;
		}));

	//攻撃中は、攻撃が終わるまで他の状態に移らない
	root->AddChild(std::make_unique<BTTask>(
		[](EnemyAIContext& bb)
		{
			return bb.isAttacking ? BTStatus::Running : BTStatus::Failure;
		}));

	//叫んでいる間は、叫び終わるまで警戒状態のまま
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (!bb.isScreaming) return BTStatus::Failure;

			ChangeStateTo<EnemyStateCaution>();
			return BTStatus::Running;
		}));

	//発見済みで見えているかつ攻撃距離内でクールタイムが終わっているなら攻撃状態に
	attack->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			//攻撃準備が完了しているか
			bool isReadyAttack = bb.isAlert && bb.canSeePlayer && bb.distanceToPlayer < param_.attackRange && bb.attackCooldown <= 0.0f && !bb.isPlayerGrabbed;

			//攻撃準備完了の条件がそろっていない場合はfalseを返す
			if (!isReadyAttack)return BTStatus::Failure;

			//マネージャーがいない場合はサクセス
			if (!attackManager_)return BTStatus::Success;

			//攻撃マネージャーが開始したらサクセス
			if (attackManager_->IsStartAttack(debugName_, std::static_pointer_cast<EnemyBase>(shared_from_this())))return BTStatus::Success;

			return BTStatus::Failure;
		}));
	attack->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeToAttackState();
			return BTStatus::Running;
		}));
	root->AddChild(std::move(attack));

	//攻撃範囲に入っているのに攻撃できない(攻撃権がない・個別のクールタイム中・ほかの敵が掴んでいる)なら
	//プレイヤーに詰め寄らず、その場で止まって待つ
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (!bb.isAlert || !bb.canSeePlayer || bb.distanceToPlayer >= param_.attackRange) return BTStatus::Failure;

			ChangeStateTo<EnemyStateWait>();
			return BTStatus::Running;
		}));

	//発見済みで見えているか,見失ってから時間がたっていないなら追跡状態に
	chase->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			return bb.isAlert && (bb.canSeePlayer || bb.lostSightPlayerTime < param_.stopChaseTime)
				? BTStatus::Success : BTStatus::Failure;
		}));
	chase->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<EnemyStateChase>();
			return BTStatus::Running;
		}));
	root->AddChild(std::move(chase));

	//発見するゲージが0より大きいか、見失った位置を調べている途中なら警戒状態
	caution->AddChild(std::make_unique<BTTask>(
		[](EnemyAIContext& bb)
		{
			return bb.detectGauge > 0.0f || bb.isSearching ? BTStatus::Success : BTStatus::Failure;
		}));
	caution->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<EnemyStateCaution>();
			return BTStatus::Running;
		}));

	//音を聞いたら、止まって音の方を向く
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			if (bb.hearTurnTime <= 0.0f) return BTStatus::Failure;
			ChangeStateTo<EnemyStateHear>();
			return BTStatus::Running;
		}));

	root->AddChild(std::move(caution));

	patrol->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			return HasPatrolRoute() ? BTStatus::Success : BTStatus::Failure;
		}));
	patrol->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<EnemyStatePatrol>();
			return BTStatus::Running;
		}));
	root->AddChild(std::move(patrol));

	//上のどれにも当てはまらないならIdle状態に
	root->AddChild(std::make_unique<BTTask>(
		[this](EnemyAIContext& bb)
		{
			ChangeStateTo<EnemyStateIdle>();
			return BTStatus::Running;
		}));

	pRootNode_ = std::move(root);
}

void EnemyBase::ChangeToAttackState()
{
	ChangeStateTo<EnemyStateAttack>();
}

void EnemyBase::UpdateBlackboard(float deltaTime)
{
	//攻撃のクールタイムを減らす
	if (blackboard_.attackCooldown > 0.0f)
	{
		blackboard_.attackCooldown -= deltaTime;
	}

	//振り返る時間を減らす
	if (blackboard_.hearTurnTime > 0.0f)
	{
		blackboard_.hearTurnTime -= deltaTime;
	}

	//見つけた瞬間から「！」を出す
	if (blackboard_.isAlert && !wasAlertForMarker_) alertMarkerTimer_ = kAlertMarkerTime;
	wasAlertForMarker_ = blackboard_.isAlert;
	alertMarkerTimer_ = (std::max)(alertMarkerTimer_ - deltaTime, 0.0f);

	//音を無視する時間を減らす
	if (blackboard_.hearCoolDownTime > 0.0f)
	{
		blackboard_.hearCoolDownTime -= deltaTime;
	}

	//プレイヤーがまだ存在していれば情報を更新する
	if (auto pPlayer = blackboard_.targetPlayer.lock())
	{
		//プレイヤーへの水平方向の向き
		Vector3 toPlayer = pPlayer->GetPos() - GetPos();
		toPlayer.y = 0.0f;
		toPlayer = toPlayer.Normalize();

		//視野角の内側にいるか
		float halfAngleRad = DegToRad(param_.viewAngle * 0.5f);
		bool isInViewAngle = GetForwardVec().Dot(toPlayer) >= cosf(halfAngleRad);

		//追跡中かどうか
		bool isChasing = blackboard_.isAlert && blackboard_.lostSightPlayerTime < param_.stopChaseTime;

		//プレイヤーとの距離
		blackboard_.distanceToPlayer = (GetPos() - pPlayer->GetPos()).Length();

		//見つける前は視野角と視認距離、追跡中は追跡距離だけで判定する
		bool isInSight = isChasing
			? blackboard_.distanceToPlayer < param_.chaseRange
			: isInViewAngle && blackboard_.distanceToPlayer < param_.viewRange;

		//見えているかどうか
		bool canSee = isInSight && HasLineOfSight(GetPos(), pPlayer->GetPos());

		//変装中かどうか(見破る敵には変装が効かない)
		bool isDisguised = pPlayer->IsZombieModel() && !param_.seeThroughDisguise;

		//プレイヤーが掴まれているかどうか
		blackboard_.isPlayerGrabbed = pPlayer->IsGrabbed();

		//プレイヤーを掴んでいるのが自分かどうか
		blackboard_.isGrabbing = (pPlayer->GetGrabber().get() == this);

		//気づかない間は見たものを使わない
		if (isDormant_) return;

		if (canSee && !isDisguised)
		{
			//距離の割合
			float rate = blackboard_.distanceToPlayer / param_.viewRange;
			rate = std::clamp(rate, 0.0f, 1.0f);

			//満タンになるまでの時間
			float detectTime = Vector3::Lerp(param_.detectTimeNear, param_.detectTimeFar, rate);

			//見えている間は発見ゲージを増やす
			blackboard_.detectGauge += deltaTime / detectTime;
			//見えていることと、最後に見た位置を記録する
			blackboard_.canSeePlayer = true;
			blackboard_.lastKnownPlayerPos = pPlayer->GetPos();
			blackboard_.lostSightPlayerTime = 0.0f;
		}
		//変装中だが見えている場合
		//ゲージはそのまま
		else if (canSee && isDisguised)
		{
			blackboard_.lostSightPlayerTime += deltaTime;
			blackboard_.canSeePlayer = false;

			//変装中にプレイヤーが視野角内で走っている場合は
			if (pPlayer->IsZombieRunning())
			{
				//プレイヤーは変装を解除
				pPlayer->CancelDisguise();
			}
		}
		else
		{
			//見えていない間は発見ゲージを減らし、見失った時間を進める
			blackboard_.detectGauge -= param_.detectGaugeDecrease * deltaTime;
			blackboard_.lostSightPlayerTime += deltaTime;
			blackboard_.canSeePlayer = false;
		}

		//常に追う敵は、変装していなければ見えていなくても居場所が分かっている扱いにする
		//(攻撃は見えているときだけなので、canSeePlayerはそのまま)
		if (isAlwaysChase_ && !isDisguised)
		{
			blackboard_.detectGauge = 1.0f;
			blackboard_.isAlert = true;
			blackboard_.lostSightPlayerTime = 0.0f;
			blackboard_.lastKnownPlayerPos = pPlayer->GetPos();
		}

		//発見ゲージを0から1の範囲に収める
		blackboard_.detectGauge = std::clamp(blackboard_.detectGauge, 0.0f, 1.0f);

		//発見ゲージが満タンになったら発見済みにして、見つけた瞬間に叫ばせる
		if (blackboard_.detectGauge >= 1.0f && !blackboard_.isAlert)
		{
			blackboard_.isAlert = true;
			blackboard_.isScreaming = true;
		}

		//見破る敵に見つかったら変装を解除する
		if (param_.seeThroughDisguise && blackboard_.isAlert && blackboard_.canSeePlayer && pPlayer->IsZombieModel())
		{
			pPlayer->CancelDisguise();
		}

		//見失ってから時間がたったら追跡をやめ、ゲージを残して不審状態で調べさせる
		if (blackboard_.isAlert && blackboard_.lostSightPlayerTime >= param_.stopChaseTime)
		{
			blackboard_.isAlert = false;
			blackboard_.detectGauge = param_.detectGaugeAfterLost;
		}
	}
	else
	{
		//プレイヤーがいなければ見えていない扱いにする
		blackboard_.canSeePlayer = false;
	}
}

bool EnemyBase::HasLineOfSight(const Vector3& from, const Vector3& to, float eyeHeight) const
{
	//ステージが設定されていなければ遮るものはない
	if (stageModelHandle_ < 0) return true;

	VECTOR start = VGet(from.x, from.y + eyeHeight, from.z);
	VECTOR end = VGet(to.x, to.y + eyeHeight, to.z);

	MV1_COLL_RESULT_POLY hit = MV1CollCheck_Line(stageModelHandle_, -1, start, end);

	return hit.HitFlag == false;
}

void EnemyBase::DrawAlertMarker() const
{
	if (isHidden_ || IsDying() || IsBoss()) return;

	//見つけた瞬間か、気づきかけている(発見ゲージが溜まりかけている)ときだけ出す
	const bool isFound = alertMarkerTimer_ > 0.0f;
	const float gauge = blackboard_.detectGauge;
	if (!isFound && (blackboard_.isAlert || gauge <= 0.0f)) return;

	//頭の上の位置を画面の座標にする。カメラの後ろや描画範囲の外なら出さない
	Vector3 markerPos = GetHeadPos();
	markerPos.y += kAlertMarkerHeight;
	const VECTOR screenPos = ConvWorldPosToScreenPos(markerPos.ToDxlibVector());
	if (screenPos.z <= 0.0f || screenPos.z >= 1.0f) return;

	//見つけた瞬間は出始めに大きくして弾ませ、終わり際に消していく
	float scale = 1.0f;
	float alphaRate = 1.0f;
	if (isFound)
	{
		const float elapsed = kAlertMarkerTime - alertMarkerTimer_;
		scale += kAlertMarkerPopScale * (std::max)(1.0f - elapsed / kAlertMarkerPopTime, 0.0f);
		alphaRate = (std::min)(alertMarkerTimer_ / kAlertMarkerFadeTime, 1.0f);
	}

	//「！」の形(下から点、すき間、棒の順に積む)
	const float halfWidth = kAlertBarWidth * 0.5f * scale;
	const float dotRadius = kAlertDotRadius * scale;
	const float barHeight = kAlertBarHeight * scale;
	const float x = screenPos.x;
	const float dotY = screenPos.y - dotRadius;
	const float barBottom = dotY - dotRadius - kAlertDotSpace * scale;
	const float barTop = barBottom - barHeight;

	const unsigned int foundColor = GetColor(230, 40, 40);
	const unsigned int gaugeColor = GetColor(255, 170, 40);
	const unsigned int black = Game::BlackColor();

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * alphaRate));

	//黒いふち
	DrawBoxAA(x - halfWidth - kAlertOutline, barTop - kAlertOutline, x + halfWidth + kAlertOutline, barBottom + kAlertOutline, black, true);
	DrawCircleAA(x, dotY, dotRadius + kAlertOutline, 16, black, true);

	if (isFound)
	{
		//見つけた瞬間は赤で塗りつぶす
		DrawBoxAA(x - halfWidth, barTop, x + halfWidth, barBottom, foundColor, true);
		DrawCircleAA(x, dotY, dotRadius, 16, foundColor, true);
	}
	else
	{
		//気づきかけているときは、発見ゲージの分だけ棒を下から塗っていく
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, kAlertBackAlpha);
		DrawBoxAA(x - halfWidth, barTop, x + halfWidth, barBottom, black, true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

		const float fillTop = barBottom - barHeight * (std::min)(gauge, 1.0f);
		DrawBoxAA(x - halfWidth, fillTop, x + halfWidth, barBottom, gaugeColor, true);
		DrawCircleAA(x, dotY, dotRadius, 16, gaugeColor, true);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
