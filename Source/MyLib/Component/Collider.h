#pragma once
#include "Component/ComponentBase.h"

enum class ColliderType
{
	Sphere,
	Capsule,
	Polygon,

	Num		//種類の数(当たり判定の関数表の大きさに使う。種類を増やすときはこの上に追加する)
};

class Collidable;
class Collider : public ComponentBase
{
public:
	Collider(ColliderType type);
	virtual~Collider() = default;

	void Init() override {}
	virtual void Update() = 0;

	/// <summary>
	/// コライダーのデバッグ描画
	/// </summary>
	/// <param name="color">描画する色</param>
	virtual void DebugDraw(unsigned int color)const = 0;

	/// <summary>
	/// コライダーの種類の取得
	/// </summary>
	/// <returns>コライダーの種類</returns>
	ColliderType GetType()const { return type_; }

	/// <summary>
	/// トリガーかどうかの取得
	/// トリガーは当たっても押し出しをせず、当たったことの通知(OnCollision)だけを行う
	/// </summary>
	bool IsTrigger()const { return isTrigger_; }

	/// <summary>
	/// トリガーかどうかの設定
	/// </summary>
	/// <param name="isTrigger">trueなら押し出しをせず通知だけ行う(攻撃判定など)</param>
	void SetIsTrigger(bool isTrigger) { isTrigger_ = isTrigger; }

	/// <summary>
	/// 当たり判定が有効かどうかの取得
	/// </summary>
	bool IsEnabled()const { return isEnabled_; }

	/// <summary>
	/// 当たり判定が有効かどうかの設定
	/// </summary>
	/// <param name="isEnabled">falseなら当たり判定もデバッグ描画も行わない</param>
	void SetIsEnabled(bool isEnabled) { isEnabled_ = isEnabled; }

	/// <summary>
	/// レイキャストの対象かどうかの取得
	/// </summary>
	bool IsRaycastTarget()const { return isRaycastTarget_; }

	/// <summary>
	/// レイキャストの対象かどうかの設定
	/// トリガーかどうかとは別に決められる(頭の判定はトリガーだがレイには当たる、など)
	/// </summary>
	/// <param name="isRaycastTarget">falseならレイキャストで無視する(攻撃判定など)</param>
	void SetIsRaycastTarget(bool isRaycastTarget) { isRaycastTarget_ = isRaycastTarget; }

	/// <summary>
	/// 攻撃を受ける判定かどうかの取得
	/// </summary>
	bool IsAttackTarget()const { return isAttackTarget_; }

	/// <summary>
	/// 攻撃を受ける判定かどうかの設定
	/// </summary>
	/// <param name="isAttackTarget">falseなら攻撃判定が当たっても無視する(移動用のカプセルや攻撃判定など)</param>
	void SetIsAttackTarget(bool isAttackTarget) { isAttackTarget_ = isAttackTarget; }

protected:

	//デバッグ描画の分割数
	//コライダーの共通で使用する定数なので基底に書いてる
	static constexpr int kDebugDivNum = 8;

	ColliderType type_;		//コライダーの種類
	bool isTrigger_ = false;	//トリガーかどうか(押し出しをしない)
	bool isEnabled_ = true;		//当たり判定が有効かどうか
	bool isRaycastTarget_ = true;	//レイキャストの対象かどうか
	bool isAttackTarget_ = true;			//攻撃を受ける判定かどうか
};

