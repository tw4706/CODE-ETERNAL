#include "PlayerCamera.h"
#include "../Player/Player.h"
#include "Matrix4x4.h"
#include "GameTime.h"
#include "Easing.h"
#include "Angle.h"
#include"Input.h"
#include <DxLib.h>
#include <algorithm>
#include <cassert>

namespace
{
	//ターゲットからのカメラの座標
	const Vector3 kDefaultTargetToCamera = { -30.0f, 0.0f,100.0f };

	//限界の角度
	const float kLimitPitch = DX_PI_F / 6.0f;

	//アームの先端の球の半径
	constexpr float kArmProbeRadius = 20.0f;

	//らーぷにかかる時間
	constexpr float kLerpRate = 0.5f;

	constexpr float kDefaultShoulderOffset = -50.0f;

	//右スティックを倒し切った時のカメラの回転速度(ラジアン/秒)
	constexpr float kCameraYawSpeed = DX_PI_F;			//左右:180度
	constexpr float kCameraPitchSpeed = DX_PI_F * 0.5f;	//上下:90度

	//通常時のFov
	constexpr float kDefaultNormalFov = DX_PI_F / 3.0f;

	//エイム時のFov
	constexpr float kDefaultAimFov = DX_PI_F / 6.0f;

	//アームが元の長さに戻るときの補間割合
	constexpr float kArmReturnLerpRate = 0.1f;

	//アームの最短の長さ
	constexpr float kArmMinLength = 20.0f;

	//安全な長さを探す二分探索の回数
	constexpr int kArmSearchNum = 8;

	//反動が戻る速さ
	constexpr float kRecoilReturnSpeed = DX_PI_F / 90.0f;

	//イベントカメラがこの割合より短くなるなら反対側を使う
	constexpr float kEventSideSwitchRate = 0.7f;

	//パリィのズームの視野角
	constexpr float kParryFov = DX_PI_F / 3.5f;

	//パリィのズームの時間
	constexpr float kParryZoomTime = 0.3f;
}

PlayerCamera::PlayerCamera() :
	CameraBase(),
	normalParam_{ kDefaultTargetToCamera, kDefaultShoulderOffset, kDefaultNormalFov, kDefaultAimFov }
{
}

void PlayerCamera::SetEventParams(const std::unordered_map<std::string, CameraEventParam>& params)
{
	eventParams_ = params;

	//演出中ならその場面の値も入れ替える
	auto it = eventParams_.find(event_.type);
	if (event_.isActive && it != eventParams_.end())
	{
		event_.param = it->second;
	}
}

void PlayerCamera::ResetNormalParam()
{
	normalParam_ = { kDefaultTargetToCamera, kDefaultShoulderOffset, kDefaultNormalFov, kDefaultAimFov };
}

PlayerCamera::~PlayerCamera()
{
}

void PlayerCamera::Init()
{
	if (!pPlayer_) return;

	//プレイヤーの注視点を取得
	cameraTarget_ = pPlayer_->GetCameraTarget();

	currentCameraTarget_ = cameraTarget_;
	currentArmLength_ = normalParam_.targetToCamera.Length();
	currentShoulderLength_ = -normalParam_.shoulderOffset;
}

void PlayerCamera::Update()
{
	//イベント中は通常のカメラの処理を行わず、イベント用の更新を行う
	if (IsEventActive())
	{
		UpdateEvent();
		CameraBase::Update();

		//デバッグで試した演出を終える
		if (debugEndTimer_ > 0.0f)
		{
			debugEndTimer_ -= GameTime::GetDeltaTime();
			if (debugEndTimer_ <= 0.0f) EndEvent();
		}
		return;
	}

	if (!pPlayer_) return;

	//経過時間の取得
	float deltaTime = GameTime::GetDeltaTime();

	//反動角度を減らす
	recoilPitch_ -= kRecoilReturnSpeed * deltaTime;

	//0.0fに戻す
	if (recoilPitch_ <= 0.0f)
	{
		recoilPitch_ = 0.0f;
	}

	cameraTarget_ = pPlayer_->GetCameraTarget();

	//カメラの回転を線形補間で行う
	if (pPlayer_->IsAiming())
	{
		currentYaw_ = Vector3::Lerp(currentYaw_, yaw_, 1.0f);
		currentPitch_ = Vector3::Lerp(currentPitch_, pitch_ + recoilPitch_, 1.0f);
	}
	else
	{
		currentYaw_ = Vector3::Lerp(currentYaw_, yaw_, kLerpRate);
		currentPitch_ = Vector3::Lerp(currentPitch_, pitch_ + recoilPitch_, kLerpRate);
	}


	//カメラ自身のyawを基準にした右ベクトルでオフセット
	Matrix4x4 yawRot = Matrix4x4::RotateY(currentYaw_);
	Vector3 right = yawRot.TransformDirection(Vector3(1.0f, 0.0f, 0.0f));
	Vector3 offsetTarget = cameraTarget_ + right * normalParam_.shoulderOffset;

	//頭から肩越しの位置へ向かう向きと長さ
	Vector3 shoulderOffset = offsetTarget - cameraTarget_;
	Vector3 shoulderDir = shoulderOffset.Normalize();
	float shoulderLength = shoulderOffset.Length();

	//頭から肩越しの位置まで、壁に当たらない長さ
	float safeShoulder = FindSafeArmLength(cameraTarget_, shoulderDir, shoulderLength);

	//長さの更新
	currentShoulderLength_ = UpdateLength(currentShoulderLength_, safeShoulder);

	//壁に当たらない、肩越しの位置
	Vector3 pivot = cameraTarget_ + shoulderDir * currentShoulderLength_;

	currentCameraTarget_ = pivot;

	//行列を用いてカメラの向きを計算
	//ピッチ→ヨーの順に回転させる
	Matrix4x4 rot = Matrix4x4::RotateX(currentPitch_) * Matrix4x4::RotateY(currentYaw_);

	//注視点からカメラへ向かう向き
	Vector3 armDir = rot.TransformDirection(normalParam_.targetToCamera).Normalize();

	//本来のアームの長さ
	float armLength = normalParam_.targetToCamera.Length();

	//壁に当たらない安全な長さ
	float safeLength = FindSafeArmLength(currentCameraTarget_, armDir, armLength);

	//長さの更新
	currentArmLength_ = UpdateLength(currentArmLength_, safeLength);

	//短くなりすぎないようにする
	currentArmLength_ = (std::max)(currentArmLength_, kArmMinLength);

	//カメラの位置 = 注視点 + 向き × 長さ
	pos_ = currentCameraTarget_ + armDir * currentArmLength_;

	cameraTarget_ = pivot;

	//イベントカメラから通常カメラへ戻す
	if (isReturning_)
	{
		returnTimer_ += deltaTime;

		float returnRate = (std::min)(returnTimer_ / returnTime_, 1.0f);
		float ease = isOpening_ ? Easing::InOutCubic(returnRate) : Easing::OutCubic(returnRate);

		pos_ = Vector3::Lerp(returnStartPos_, pos_, ease);
		cameraTarget_ = Vector3::Lerp(returnStartTarget_, cameraTarget_, ease);

		if (returnRate >= 1.0f)
		{
			isReturning_ = false;
			isOpening_ = false;
		}
	}

	//プレイヤーがエイムしているかどうかで視野角を決定
	StartZoom(UpdateTimedZoom(pPlayer_->IsAiming() ? normalParam_.aimFov : normalParam_.normalFov));

	//右スティック入力でカメラ回転
	Vector3 stickRight = Input::GetInstance().GetStickRight();

	AddRotation(-stickRight.x * kCameraYawSpeed * yawRate_ * assistRate_ * deltaTime,
		stickRight.z * kCameraPitchSpeed * pitchRate_ * assistRate_ * deltaTime);

	//エイムアシストの吸い付き
	AddRotation(assistYaw_, assistPitch_);
	assistYaw_ = 0.0f;
	assistPitch_ = 0.0f;

	//基底クラスの更新処理
	CameraBase::Update();
}

void PlayerCamera::AddRotation(float yaw, float pitch)
{
	yaw_ += yaw;
	pitch_ += pitch;
	pitch_ = std::clamp(pitch_, -kLimitPitch, kLimitPitch);
}

void PlayerCamera::SetRotation(float yaw, float pitch)
{
	yaw_ = yaw;
	pitch_ = pitch;

	pitch_ = std::clamp(pitch_, -kLimitPitch, kLimitPitch);

	currentYaw_ = yaw_;
	currentPitch_ = pitch_;
}

float PlayerCamera::UpdateLength(float current, float target)
{
	if (target < current)
	{
		//壁に近づくときは即座に
		current = target;
	}
	else
	{
		//離れるときはゆっくり戻す
		current = Vector3::Lerp(current, target, kArmReturnLerpRate);
	}

	return current;
}

bool PlayerCamera::CalcEventDir(Vector3& base, Vector3& target, Vector3& forward, Vector3& side) const
{
	if (!pPlayer_) return false;

	//プレイヤーの頭と敵の見る位置
	Vector3 playerHead = pPlayer_->GetCameraTarget();
	Vector3 enemyHead = event_.enemyPos + Vector3(0.0f, event_.param.targetHeight, 0.0f);

	//カメラの基準はプレイヤーの頭
	base = playerHead;

	//注視点は敵寄り
	target = Vector3::Lerp(playerHead, enemyHead, event_.param.targetRate);

	//プレイヤーから敵への水平な向き
	forward = enemyHead - playerHead;
	forward.y = 0.0f;
	if (forward.LengthSq() < 0.0001f) return false;
	forward = forward.Normalize();

	//横方向
	side = Vector3(0.0f, 1.0f, 0.0f).Cross(forward);
	return true;
}

Vector3 PlayerCamera::CalcEventOffset(const Vector3& forward, const Vector3& side, float sideSign) const
{
	const CameraEventParam& param = event_.param;
	return side * (param.sideDistance * sideSign) - forward * param.backDistance + Vector3(0.0f, param.height, 0.0f);
}

void PlayerCamera::SetSensivirity(float yawRate, float pitchRate)
{
	yawRate_ = yawRate;
	pitchRate_ = pitchRate;
}

void PlayerCamera::SetAimAssist(float rate, float yawAdd, float pitchAdd)
{
	assistRate_ = rate;
	assistYaw_ = yawAdd;
	assistPitch_ = pitchAdd;
}

void PlayerCamera::AddRecoil(float recoilPitch)
{
	recoilPitch_ += recoilPitch;
}

const CameraEventParam& PlayerCamera::GetEventParam(const std::string& type) const
{
	auto it = eventParams_.find(type);
	assert(it != eventParams_.end() && "CameraEventParam.csvにない場面です");
	return it->second;
}

void PlayerCamera::StartBiteEvent(const Vector3& enemyPos, float duration)
{
	StartEvent("Bite", enemyPos, duration);
}

void PlayerCamera::StartBossIntroEvent(const Vector3& landPos,float duration)
{
	StartEvent("Intro", landPos,duration);

	//演出中の向きはプレイヤーから着地点への向きで固定する
	if (!pPlayer_) return;
	Vector3 forward = landPos - pPlayer_->GetPos();
	forward.y = 0.0f;
	event_.fixedForward = (forward.LengthSq() > 0.0001f) ? forward.Normalize() : Vector3(0.0f, 0.0f, 1.0f);
}

void PlayerCamera::StartBossJumpEvent(const Vector3& bossPos, const Vector3& landPos, float duration)
{
	StartEvent("IntroJump", bossPos, duration);

	//ボスが跳ぶ向き(屋上から着地点へ)。カメラの位置はUpdateEventで毎フレーム決める(調整画面の値をすぐ反映するため)
	Vector3 forward = landPos - bossPos;
	forward.y = 0.0f;
	event_.jumpForward = (forward.LengthSq() > 0.0001f) ? forward.Normalize() : Vector3(0.0f, 0.0f, 1.0f);
	event_.landPos = landPos;
}

void PlayerCamera::StartFinishEvent(const Vector3& neckPos, float duration)
{
	StartEvent("Finish", neckPos, duration);
}

void PlayerCamera::OnFinishHit(float duration)
{
	StartEvent("DownHit", event_.enemyPos, duration);
}

void PlayerCamera::StartDefeatEvent(const Vector3& enemyPos, float duration)
{
	StartEvent("Defeat", enemyPos, duration);
}

void PlayerCamera::StartBossGrabEvent(const Vector3& neckPos, float duration)
{
	StartEvent("BossGrab", neckPos, duration);
}

void PlayerCamera::StartDownComboEvent(const Vector3& neckPos, float duration)
{
	StartEvent("DownCombo", neckPos, duration);
}

void PlayerCamera::StartParryZoom()
{
	StartTimedZoom(kParryFov, kParryZoomTime);
}

void PlayerCamera::StartTimedZoom(float fov, float time)
{
	zoomFov_ = fov;
	zoomTimer_ = time;
}

void PlayerCamera::ClearTimedZoom()
{
	zoomTimer_ = 0.0f;
}

float PlayerCamera::UpdateTimedZoom(float baseFov)
{
	if (zoomTimer_ <= 0.0f) return baseFov;

	zoomTimer_ -= GameTime::GetDeltaTime();
	return zoomFov_;
}

void PlayerCamera::StartEvent(const std::string& type, const Vector3& enemyPos, float duration)
{
	const CameraEventParam& param = GetEventParam(type);

	//各要素の初期化
	event_.type = type;
	event_.param = param;
	debugEndTimer_ = 0.0f;
	event_.isActive = true;
	event_.isShaking = param.isShakeOnStart;
	event_.enemyPos = enemyPos;
	event_.timer = 0.0f;
	event_.shakeTimer = 0.0f;
	event_.sideSign = 1.0f;
	isReturning_ = false;

	//寄せる前のカメラを保存
	event_.startPos = pos_;
	event_.startTarget = cameraTarget_;
	event_.duration = duration;

	//通常の視野角に戻す
	StartZoom(normalParam_.normalFov);

	//カメラの揺らし
	if (param.startShakeTime > 0.0f)
	{
		Shake(param.startShakeTime, param.startShakePower);
	}

	Vector3 base, target, forward, side;
	if (!CalcEventDir(base, target, forward, side)) return;

	//今のカメラに近い側を優先
	float preferSign = ((pos_ - base).Dot(side) >= 0.0f) ? 1.0f : -1.0f;

	//置く側が決まっていればそちらを優先
	if (param.fixedSide != 0.0f) preferSign = param.fixedSide;

	//両側の壁に当たらない長さ
	Vector3 preferOffset = CalcEventOffset(forward, side, preferSign);
	Vector3 otherOffset = CalcEventOffset(forward, side, -preferSign);
	float fullLength = preferOffset.Length();
	float preferSafe = FindSafeArmLength(base, preferOffset.Normalize(), fullLength);
	float otherSafe = FindSafeArmLength(base, otherOffset.Normalize(), fullLength);

	//優先側が狭すぎて反対側のほうが広いなら反対側
	if (preferSafe < fullLength * kEventSideSwitchRate && otherSafe > preferSafe)
	{
		event_.sideSign = -preferSign;
	}
	else
	{
		event_.sideSign = preferSign;
	}
}

void PlayerCamera::UpdateEvent()
{
	const CameraEventParam& param = event_.param;

	//イベントが始まってからの経過時間
	event_.timer += GameTime::GetDeltaTime();

	//登場演出のカメラは、開始時のカメラからBlendTime秒かけて寄せる(0ならパッと切り替える)
	const float introBlend = (param.blendTime > 0.0f)
		? Easing::InOutCubic((std::min)(event_.timer / param.blendTime, 1.0f))
		: 1.0f;

	//ボス登場の飛び降りは、置いた場所から動かずにボスを目で追う
	if (event_.type == "IntroJump")
	{
		//着地点の先に置いて動かさない(BackDistanceは着地点から先の距離として使う)
		Vector3 upVec = { 0.0f, 1.0f, 0.0f };
		const Vector3 side = upVec.Cross(event_.jumpForward);
		const Vector3 eventPos = event_.landPos + event_.jumpForward * param.backDistance + side * param.sideDistance + upVec * param.height;

		const Vector3 eventTarget = event_.enemyPos + Vector3(0.0f, param.targetHeight, 0.0f);
		pos_ = Vector3::Lerp(event_.startPos, eventPos, introBlend);
		cameraTarget_ = Vector3::Lerp(event_.startTarget, eventTarget, introBlend);
		return;
	}

	//登場演出は固定の向きで敵を追う(敵がプレイヤーの真上を通っても止まったり反転したりしないように)
	if (event_.type == "Intro")
	{
		//上方向のベクトル
		const Vector3 upVec = { 0.0f, 1.0f, 0.0f };

		const Vector3 eventPos = event_.enemyPos - event_.fixedForward * param.backDistance + upVec *param.height;
		const Vector3 eventTarget = event_.enemyPos + upVec *param.targetHeight;
		pos_ = Vector3::Lerp(event_.startPos, eventPos, introBlend);
		cameraTarget_ = Vector3::Lerp(event_.startTarget, eventTarget, introBlend);
		return;
	}

	Vector3 base, target, forward, side;
	if (!CalcEventDir(base, target, forward, side)) return;

	//決めた側の肩へのオフセット
	Vector3 offset = CalcEventOffset(forward, side, event_.sideSign);
	Vector3 dir = offset.Normalize();

	//時間とともに押し込む
	float push = Easing::InOutCubic((std::min)(event_.timer / event_.duration, 1.0f));
	offset = offset * Vector3::Lerp(1.0f, param.pushInRate, push);
	StartZoom(UpdateTimedZoom(Vector3::Lerp(normalParam_.normalFov, param.pushInFov, push)));

	//壁に当たらない長さ
	float safeLength = FindSafeArmLength(base, dir, offset.Length());
	safeLength = (std::max)(safeLength, kArmMinLength);

	//イベントのカメラの座標
	Vector3 eventPos = base + dir * safeLength;

	//寄せる割合(プレイヤーのアニメーションのフレームで決める)
	float blendRate = 0.0f;
	if (param.syncEndFrame > param.syncStartFrame)
	{
		const float frame = pPlayer_->GetAnimTime();
		blendRate = std::clamp((frame - param.syncStartFrame) / (param.syncEndFrame - param.syncStartFrame), 0.0f, 1.0f);
	}
	else
	{
		blendRate = (std::min)(event_.timer / param.blendTime, 1.0f);
	}
	float ease = Easing::InOutCubic(blendRate);

	//寄せ終わったら一定間隔で揺らす
	if (blendRate >= 1.0f && event_.isShaking)
	{
		event_.shakeTimer += GameTime::GetDeltaTime();
		if (event_.shakeTimer >= param.shakeInterval)
		{
			event_.shakeTimer -= param.shakeInterval;
			Shake(param.shakeTime, param.shakePower);
		}
	}

	//カメラの位置と注視点
	pos_ = Vector3::Lerp(event_.startPos, eventPos, ease);
	cameraTarget_ = Vector3::Lerp(event_.startTarget, target, ease);
}

void PlayerCamera::StartOpening(const Vector3& pos, const Vector3& target, float time)
{
	isReturning_ = true;
	isOpening_ = true;
	returnTimer_ = 0.0f;
	returnTime_ = time;
	returnStartPos_ = pos;
	returnStartTarget_ = target;
}

void PlayerCamera::EndEvent()
{
	//イベント中でなければ何もしない
	if (!event_.isActive) return;

	event_.isActive = false;

	//戻し始めのカメラを保存
	isReturning_ = true;
	returnTimer_ = 0.0f;
	returnStartPos_ = pos_;
	returnStartTarget_ = cameraTarget_;
	returnTime_ = event_.param.returnTime;
	isOpening_ = false;

	//プレイヤーの背後から敵を向く
	Vector3 base, target, forward, side;
	if (CalcEventDir(base, target, forward, side))
	{
		SetRotation(Character::DirToYaw(forward), 0.0f);
	}
}

float PlayerCamera::FindSafeArmLength(const Vector3& start, const Vector3& dir, float length)
{
	//ステージが設定されていなければ当たらないものとする
	if (stageModelHandle_ < 0) return length;

	//長さlenのアームの先に球を滑らせたとき、ステージに当たるか
	auto isHit = [&](float armLength)
		{
			Vector3 end = start + dir * armLength;
			MV1_COLL_RESULT_POLY_DIM result = MV1CollCheck_Capsule(stageModelHandle_, -1,
				start.ToDxlibVector(), end.ToDxlibVector(), kArmProbeRadius);
			bool hit = (result.HitNum > 0);
			MV1CollResultPolyDimTerminate(result);
			return hit;
		};

	//本来の長さで当たらなければ、そのまま返す
	if (!isHit(length)) return length;

	//当たらない一番長い長さを二分探索で探す
	float shortLen = 0.0f;
	float longLen = length;
	for (int i = 0; i < kArmSearchNum; i++)
	{
		float midLen = (shortLen + longLen) * 0.5f;
		if (isHit(midLen))
		{
			longLen = midLen;       //当たった → もっと短く
		}
		else
		{
			shortLen = midLen;      //当たらない → もっと長く
		}
	}
	return shortLen;
}
