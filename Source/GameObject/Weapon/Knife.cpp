#include "Knife.h"
#include "EffectManager.h"

namespace
{
	//モデルパス
	const wchar_t* kModelPath = L"Data/MV1/Axe.mv1";

	//移動成分・回転成分
	const Vector3 kTranslate = { 10.0f,8.0f,-2.0f };
	const Vector3 kRotate = { DX_PI_F,-DX_PI_F,DX_PI_F / 2.0f };
}

Knife::Knife()
{
}

Knife::~Knife()
{
}

void Knife::Init()
{
	//モデルの読み込みと握る位置の設定
	LoadModel(kModelPath, kTranslate, kRotate);
}

void Knife::Update()
{
}

void Knife::Draw()
{
	model_.Draw();
}

void Knife::PlayBloodEffect(const Vector3& pos, const Vector3& rot)
{
	EffectManager::GetInstance().Play(EffectManager::EffectType::KnifeBlood, pos, rot);
}

const wchar_t* Knife::GetModelPath()
{
	return kModelPath;
}
