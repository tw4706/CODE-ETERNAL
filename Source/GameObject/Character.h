#pragma once
#include "Collidable.h"
#include "Component/MoveComponent.h"
#include "Animation.h"
#include "Model.h"
#include <memory>
#include <vector>

class StateBase;
class SphereCollider;
class ThrowObject;
class Character :public Collidable, public std::enable_shared_from_this<Character>
{
public:
	Character();
	virtual ~Character();

	/// <summary>
	/// 描画
	/// </summary>
	void Draw() override;

	/// <summary>
	/// モデルの行列を設定した後、描画する直前に呼ばれる
	/// </summary>
	virtual void OnBeforeDraw() {}

	/// <summary>
	/// 影用の描画。シャドウマップに書き込むときに呼ぶ
	/// </summary>
	virtual void DrawShadow() { Character::Draw(); }

	/// <summary>
	/// 今の位置と向きをモデルの行列に設定する
	/// </summary>
	void ApplyModelMatrix();

	/// <summary>
	/// 衝突判定
	/// </summary>
	/// <param name="other">当たった相手</param>
	/// <param name="myCollider">自身のコライダー</param>
	/// <param name="otherCollider">相手のコライダー</param>
	/// <param name="hitInfo">自身から見た衝突情報</param>
	virtual void OnCollision(Collidable& other, Collider& colliderA, Collider& colliderB, const HitInfo& hitInfo) override;

	/// <summary>
	/// ダメージ処理
	/// </summary>
	/// <param name="damage">ダメージ量</param>
	virtual void OnDamage(int damage);

	/// <summary>
	/// 体力が0になったときの処理
	/// 基本はすぐに削除するが、死亡演出があるキャラクターはオーバーライドする
	/// </summary>
	virtual void OnDeath();

	/// <summary>
	/// 体力が0になっているか
	/// </summary>
	bool IsDying()const { return hp_ <= 0; }

	/// <summary>
	/// 体力の取得
	/// </summary>
	int GetHP()const { return hp_; }

	/// <summary>
	/// 最大体力の取得
	/// </summary>
	int GetMaxHP()const { return maxHp_; }
	/// <summary>
	/// 最大体力の設定
	/// </summary>
	/// <param name="maxHp">最大体力</param>
	void SetMaxHP(int maxHp);

	/// <summary>
	/// 回復
	/// </summary>
	/// <param name="hp">hpの回復量</param>
	void Heal(int hp);

	/// <summary>
	/// 体力の設定(0から最大体力の間に収める)
	/// </summary>
	/// <param name="hp">体力</param>
	void SetHP(int hp);

	/// <summary>
	/// 移動速度(m/s)の取得・設定
	/// </summary>
	float GetMoveSpeed()const { return moveSpeed_; }
	void SetMoveSpeed(float speed) { moveSpeed_ = speed; }

	/// <summary>
	/// 移動用コンポーネントの取得
	/// </summary>
	MoveComponent* GetMoveComponent()const { return pMoveComponent_; }

	/// <summary>
	/// 状態の遷移
	/// </summary>
	/// <param name="nextState">次の遷移先</param>
	/// <param name="forceRestart">trueなら同じ種類のステートでもExit→Enterをやり直す</param>
	void ChangeState(std::shared_ptr<StateBase> nextState, bool forceRestart = false);

	/// <summary>
	/// アニメーションの状態の遷移
	/// </summary>
	/// <param name="state">アニメーションの状態</param>
	void ChangeAnimation(Animation::AnimationState state) { GetCurrentAnimation().ChangeState(state); }

	/// <summary>
	/// アニメーションが終了したかどうかを判定
	/// </summary>
	/// <returns>アニメーションが終了している場合はtrueを返し、そうでない場合はfalseを返す</returns>
	bool IsAnimationEnd() const { return GetCurrentAnimation().IsEnd(); }

	/// <summary>
	/// 現在のアニメーションの状態の取得
	/// </summary>
	/// <returns>アニメーションの状態</returns>
	Animation::AnimationState GetAnimationState() const { return GetCurrentAnimation().GetState(); }

	/// <summary>
	/// 現在のアニメーションの時間を取得
	/// </summary>
	/// <returns>現在のアニメーション時間</returns>
	float GetAnimTime()const { return GetCurrentAnimation().GetCurrentAnimTime(); }

	/// <summary>
	/// 方向ブレンド再生中の移動方向の設定
	/// </summary>
	/// <param name="localDir">キャラクターから見た移動方向</param>
	void SetAnimationBlendDirection(const Vector3& localDir) { GetCurrentAnimation().SetBlendDirection(localDir); }

	/// <summary>
	/// アニメーションの進み具合の取得
	/// </summary>
	/// <returns>進み具合(0～1)</returns>
	float GetAnimationProgress()const { return GetCurrentAnimation().GetProgress(); }

	/// <summary>
	/// アニメーションの進み具合の設定
	/// </summary>
	/// <param name="progress">進み具合(0～1)</param>
	void SetAnimationProgress(float progress) { GetCurrentAnimation().SetProgress(progress); }

	/// <summary>
	/// 回転の更新
	/// </summary>
	/// <param name="targetAngle">次の目標角度</param>
	void UpdateRotate(float targetAngle);

	/// <summary>
	/// 正面ベクトルの取得
	/// </summary>
	/// <returns>正面ベクトルを返す</returns>
	Vector3 GetForwardVec()const;

	/// <summary>
	/// 方向ベクトルを、その方向を向くためのY軸の角度に変換する
	/// </summary>
	/// <param name="dir">向きたい方向(Y方向は考慮しない)</param>
	/// <returns>Y軸の角度</returns>
	static float DirToYaw(const Vector3& dir);

	/// <summary>
	/// 水平方向の速度を0にして止める
	/// </summary>
	void StopMove();

	/// <summary>
	/// 攻撃の開始
	/// </summary>
	void StartAttack();

	/// <summary>
	/// 攻撃の終了
	/// </summary>
	void EndAttack();

	/// <summary>
	/// 誰に攻撃されたかを呼ぶ関数
	/// </summary>
	/// <param name="chracter"></param>
	virtual void OnAttacked(Character& chracter) {}

	/// <summary>
	/// パリィ中かどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsParrying() const { return false; }

protected:
	/// <summary>
	/// ステートから操作するアニメーションの取得
	/// 見た目を切り替えるキャラクターはオーバーライドして、使っている方を返す
	/// </summary>
	virtual Animation& GetCurrentAnimation() { return animation_; }
	virtual const Animation& GetCurrentAnimation()const { return animation_; }

	/// <summary>
	/// 現在のステートの更新
	/// </summary>
	void UpdateState();

	/// <summary>
	/// 攻撃コライダーを作成して登録する
	/// </summary>
	void CreateAttackCollider();

	/// <summary>
	/// 攻撃コライダーの有効・無効と位置の更新
	/// </summary>
	void UpdateAttackCollider();

	/// <summary>
	/// 攻撃が相手に当たったときの処理
	/// </summary>
	/// <param name="target">攻撃が当たった相手</param>
	virtual void OnAttackHit(Character& target) {}

	/// <summary>
	/// 攻撃が物に当たったときの処理
	/// </summary>
	/// <param name="object">攻撃が当たった物</param>
	virtual void OnAttackHitObject(ThrowObject& object) {}

	//体力
	int hp_ = 0;

	//最大体力
	int maxHp_ = 0;

	//移動速度
	float moveSpeed_ = 0.0f;

	//回転の補間速度
	float rotateLerpRate_ = 0.2f;

	//描画するときだけモデルに足すY軸の回転オフセット
	float modelYawOffset_ = 0.0f;

	//描画するときだけモデルに足す位置のオフセット
	Vector3 drawOffset_ = { 0.0f,0.0f,0.0f };

	//首のフレーム
	int neckFrame_ = -1;

	//腰のフレーム
	int spineFrame_ = -1;

	//モデル
	Model model_;

	//アニメーション
	Animation animation_;

	//MoveComponentのポインタ
	MoveComponent* pMoveComponent_ = nullptr;

	//現在のステート
	std::shared_ptr<StateBase> pCurrentState_ = nullptr;

	//攻撃コライダーを有効にするアニメーションの時間
	float attackHitStartTime_ = 0.0f;
	float attackHitEndTime_ = 0.0f;

	//攻撃コライダーの半径
	float attackColliderRadius_ = 0.0f;

	//攻撃コライダーを置く位置
	float attackColliderForward_ = 0.0f;
	float attackColliderHeight_ = 0.0f;

private:
	/// <summary>
	/// 攻撃コライダーが何かに当たったときの処理
	/// </summary>
	/// <param name="other">当たった相手</param>
	/// <param name="otherCollider">相手の当たったコライダー</param>
	void HandleAttackHit(Collidable& other, Collider& otherCollider);

	//攻撃中かどうか
	bool isAttacking_ = false;

	//今回の攻撃ですでに当てた相手
	std::vector<const Collidable*> hitTargets_;

	//攻撃コライダー(CreateAttackColliderを呼ばなければnullptrのまま)
	SphereCollider* pAttackCollider_ = nullptr;
};

