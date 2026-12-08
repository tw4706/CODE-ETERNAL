#pragma once
#include"Vector3.h"
#include"Matrix4x4.h"
#include "./Component/ComponentBase.h"
#include <vector>
#include <memory>

class GameObject
{
public:
	GameObject();
	virtual ~GameObject();

	virtual void Init() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;

	/// <summary>
	/// 死んでいるかどうかの判定
	/// </summary>
	/// <returns>死んでいる場合はtrue,そうでない場合はfalseを返す</returns>
	bool IsDead() const { return isDead_; }

	/// <summary>
	/// 死亡処理
	/// </summary>
	void Death() { isDead_ = true; }

	/// <summary>
	/// 位置・回転角度・拡大率の取得
	/// 取得したものからは書き換えられないようにし、書き換えはSetを通す
	/// </summary>
	const Vector3& GetPos() const { return pos_; }
	const Vector3& GetRotate() const { return rotate_; }
	const Vector3& GetScale() const { return scale_; }

	/// <summary>
	/// 位置・回転角度・拡大率の設定
	/// </summary>
	void SetPos(const Vector3& pos) { pos_ = pos; }
	void SetRotate(const Vector3& rotate) { rotate_ = rotate; }
	void SetScale(const Vector3& scale) { scale_ = scale; }

	/// <summary>
	/// 行列計算の取得
	/// </summary>
	/// <returns></returns>
	Matrix4x4 GetWorldMatrix()const;

	/// <summary>
	/// コンポーネントの追加
	/// </summary>
	/// <param name="pComponet">コンポーネント</param>
	void AddComponent(std::unique_ptr<ComponentBase>pComponet);

	/// <summary>
	/// 指定した型のコンポーネントを取得する
	/// </summary>
	/// <typeparam name="T">取得したいコンポーネントの型</typeparam>
	/// <returns>見つかった場合はそのポインタ、見つからない場合はnullptr</returns>
	template<class T>
	T* GetComponent() const
	{
		static_assert(std::is_base_of<ComponentBase, T>::value,
			"T must be derived from ComponentBase");

		for (auto& pComponent : pComponents_)
		{
			T* pFound = dynamic_cast<T*>(pComponent.get());
			if (pFound != nullptr)
			{
				return pFound;
			}
		}
		return nullptr;
	}

	/// <summary>
	/// 指定した型のコンポーネントを全て取得する
	/// </summary>
	/// <typeparam name="T">取得したいコンポーネントの型</typeparam>
	/// <returns>見つかったコンポーネントのポインタのリスト</returns>
	template<class T>
	std::vector<T*> GetComponents() const
	{
		static_assert(std::is_base_of<ComponentBase, T>::value,
			"T must be derived from ComponentBase");

		std::vector<T*> result;
		for (auto& pComponent : pComponents_)
		{
			T* pFound = dynamic_cast<T*>(pComponent.get());
			if (pFound != nullptr)
			{
				result.push_back(pFound);
			}
		}
		return result;
	}

protected:
	//死んでいるかどうか
	bool isDead_ = false;

	//位置
	Vector3 pos_ = { 0.0f,0.0f,0.0f };

	//角度
	Vector3 rotate_ = { 0.0f,0.0f,0.0f };

	//拡大率
	Vector3 scale_ = { 1.0f,1.0f,1.0f };

	//コンポーネントのリスト
	std::vector<std::unique_ptr<ComponentBase>> pComponents_;
};

