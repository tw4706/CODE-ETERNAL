#include "CameraBase.h"
#include "GameTime.h"
#include<Dxlib.h>

namespace 
{
    //カメラのNear・Far
    constexpr float kCameraNear = 10.0f;
    constexpr float kCameraFar = 10000.0f;

    constexpr float kCameraFov = DX_PI_F / 3.0f;
    constexpr float kCameraFovTarget = DX_PI_F / 3.0f;

    //光の方向
    constexpr float kLightDirection = -1.8f;

    //乱数のオフセット
    constexpr float kRandomOffset = 0.5f;

    //乱数の範囲
    constexpr float kRandomScale = 2.0f;

    //Fovの補間割合
    constexpr float kFovLerpRate = 0.15f;
}

CameraBase::CameraBase():
    pos_({ 0.0f, 0.0f, 0.0f }),
    cameraTarget_(0.0f, 0.0f, 0.0f),
    fov_(kCameraFov),
    fovTarget_(kCameraFovTarget),
    yaw_(0.0f),
    pitch_(0.0f),
    currentYaw_(0.0f),
    currentPitch_(0.0f),
    shakeTime_(0.0f),
    shakePower_(0.0f)
{
}

CameraBase::~CameraBase()
{
}

void CameraBase::Update()
{
    fov_ = Vector3::Lerp(fov_, fovTarget_, kFovLerpRate);

    //カメラの位置・注視点の計算
    UpdateRenderSystem();
}

void CameraBase::Shake(float time, float power)
{
    shakeTime_ = time;
    shakePower_ = power;
}

void CameraBase::StartZoom(float fov) 
{
    fovTarget_ = fov;
}

Vector3 CameraBase::UpdateShake()
{
    if (shakeTime_ <= 0.0f) return Vector3(0, 0, 0);
    shakeTime_ -= GameTime::GetDeltaTime();

    float rx = ((float)rand() / RAND_MAX - kRandomOffset) * kRandomScale;
    float ry = ((float)rand() / RAND_MAX - kRandomOffset) * kRandomScale;
    float rz = ((float)rand() / RAND_MAX - kRandomOffset) * kRandomScale;

    return Vector3(rx * shakePower_, ry * shakePower_, rz * shakePower_);
}

void CameraBase::UpdateRenderSystem() 
{
    //シェイクを加算した最終的な描画座標
    Vector3 cameraPos = pos_ + UpdateShake();

    //カメラに座標と注視点を反映
    SetCameraPositionAndTarget_UpVecY(cameraPos.ToDxlibVector(), cameraTarget_.ToDxlibVector());
    SetupCamera_Perspective(fov_);
    SetCameraNearFar(kCameraNear, kCameraFar);

    //カメラの向きに合わせてライトの方向を調整
    Vector3 lightDir = (cameraTarget_ - cameraPos).Normalize();
    lightDir.y = kLightDirection;
    lightDir = lightDir.Normalize();
    SetLightDirection(lightDir.ToDxlibVector());
}
