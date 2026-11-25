#pragma once

class GameObject;

//コンポーネントの基底クラス
//コンポーネントの更新は、GameObjectがまとめて行うのではなく
//そのコンポーネントを扱うクラスが行う
class ComponentBase
{
public:
	virtual ~ComponentBase() = default;

	virtual void Init() {}
	virtual void Update() {}

	/// <summary>
	/// 持ち主の設定
	/// </summary>
	/// <param name="owner">持ち主</param>
	void SetOwner(GameObject* owner) { pOwner_ = owner; }

	/// <summary>
	/// 持ち主の取得
	/// </summary>
	/// <returns>持ち主</returns>
	GameObject* GetOwner() const { return pOwner_; }
protected:

	//持ち主
	GameObject* pOwner_ = nullptr;
};

