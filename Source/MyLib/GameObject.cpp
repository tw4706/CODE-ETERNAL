#include "GameObject.h"

GameObject::GameObject()
{
}

GameObject::~GameObject()
{
}

Matrix4x4 GameObject::GetWorldMatrix() const
{
	//Šgks—ñ
	Matrix4x4 scaleMat = Matrix4x4::Scale(scale_.x, scale_.y, scale_.z);
	//‰ñ“]s—ñ
	Matrix4x4 rotateMat = Matrix4x4::RotateX(rotate_.x) * Matrix4x4::RotateY(rotate_.y) * Matrix4x4::RotateZ(rotate_.z);
	//ˆÚ“®s—ñ
	Matrix4x4 transMat = Matrix4x4::Translate(pos_.x, pos_.y, pos_.z);

	//s—ñ‚Ì‡¬
	Matrix4x4 worldMat = scaleMat * rotateMat * transMat;

	//‡¬‚µ‚½‚à‚Ì‚ğ•Ô‚·
	return worldMat;
}

void GameObject::AddComponent(std::unique_ptr<ComponentBase> pComponet)
{
	pComponet->SetOwner(this);
	pComponet->Init();
	pComponents_.push_back(std::move(pComponet));
}
