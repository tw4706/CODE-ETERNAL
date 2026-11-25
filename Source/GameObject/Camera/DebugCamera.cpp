#include "DebugCamera.h"
#include "Angle.h"
#include "Input.h"
#include "GameTime.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>

namespace
{
	//移動の速さ
	constexpr float kMoveSpeed = 200.0f;

	//速さの倍率
	constexpr float kCameraSpeedRate= 4.0f;

	//マウスを1ピクセル動かしたときの回転量
	constexpr float kMouseSensitivity = 0.005f;

	//右スティックを倒し切ったときの回転の速さ
	constexpr float kStickRotateSpeed = DX_PI_F;

	//ピッチの限界
	constexpr float kLimitPitch = DegToRad(89.0f);
}

DebugCamera::DebugCamera() :
	CameraBase()
{
}

DebugCamera::~DebugCamera()
{
}

void DebugCamera::Init()
{
	GetMousePoint(&lastMouseX_, &lastMouseY_);
	wasMouseDrag_ = false;
}

void DebugCamera::Update()
{
	float deltaTime = GameTime::GetDeltaTime();

	UpdateRotate(deltaTime);
	UpdateMove(deltaTime);

	//注視点は、今の位置から前方向に1進んだ点
	cameraTarget_ = pos_ + GetForward();

	//基底クラスの更新処理(DxLibにカメラを設定する)
	CameraBase::Update();
}

void DebugCamera::CopyCamera(const CameraBase& camera)
{
	pos_ = camera.GetPos();

	//相手のカメラの向きから、ヨー角とピッチ角を逆算する
	Vector3 dir = (camera.GetCameraTarget() - camera.GetPos()).Normalize();
	yaw_ = std::atan2(dir.x, dir.z);
	pitch_ = std::asin(std::clamp(dir.y, -1.0f, 1.0f));
	pitch_ = std::clamp(pitch_, -kLimitPitch, kLimitPitch);

	//切り替えた瞬間にマウスの移動量が入らないようにする
	Init();
}

void DebugCamera::UpdateRotate(float deltaTime)
{
	//マウスの右ボタンを押している間だけ、マウスの移動量で回す
	int mouseX = 0;
	int mouseY = 0;
	GetMousePoint(&mouseX, &mouseY);
	bool isMouseDrag = (GetMouseInput() & MOUSE_INPUT_RIGHT) != 0;

	//押し始めたフレームは前の座標が古いので回さない
	if (isMouseDrag && wasMouseDrag_)
	{
		yaw_ += (mouseX - lastMouseX_) * kMouseSensitivity;
		pitch_ -= (mouseY - lastMouseY_) * kMouseSensitivity;
	}
	lastMouseX_ = mouseX;
	lastMouseY_ = mouseY;
	wasMouseDrag_ = isMouseDrag;

	//右スティックでも回せるようにする
	Vector3 stickRight = Input::GetInstance().GetStickRight();
	yaw_ += -stickRight.x * kStickRotateSpeed * deltaTime;
	pitch_ += stickRight.z * kStickRotateSpeed * deltaTime;

	pitch_ = std::clamp(pitch_, -kLimitPitch, kLimitPitch);
}

void DebugCamera::UpdateMove(float deltaTime)
{
	const Input& input = Input::GetInstance();

	//矢印キー・左スティックの入力
	Vector3 moveInput = input.GetRawMoveInput();

	//向いている方向を基準にした移動方向
	Vector3 move = GetForward() * moveInput.z + GetRight() * moveInput.x;

	//上下はワールドのY方向にそのまま動かす
	if (input.IsPressed("debugCameraUp"))   move.y += 1.0f;
	if (input.IsPressed("debugCameraDown")) move.y -= 1.0f;

	if (move.LengthSq() <= 0.0f) return;

	float speed = kMoveSpeed;
	if (input.IsPressed("debugCameraFast"))
	{
		speed *= kCameraSpeedRate;
	}

	pos_ += move.Normalize() * speed * deltaTime;
}

Vector3 DebugCamera::GetForward() const
{
	//ヨー0・ピッチ0で+Z方向を向く
	return Vector3(std::sin(yaw_) * std::cos(pitch_),std::sin(pitch_),std::cos(yaw_) * std::cos(pitch_));
}

Vector3 DebugCamera::GetRight() const
{
	//上方向と前方向の外積を水平にしたもの
	return Vector3(std::cos(yaw_), 0.0f, -std::sin(yaw_));
}
