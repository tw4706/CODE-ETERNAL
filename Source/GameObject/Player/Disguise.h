#pragma once
#include"Animation.h"
#include"Model.h"

class Vector3;
class Disguise
{
public:
	/// <summary>
	/// 使うモデルのパス(先読み用)
	/// </summary>
	static const wchar_t* GetModelPath();

	Disguise();
	virtual~Disguise();

	void Init();
	void Update(const Vector3&pos);

	/// <summary>
	/// 変装中ならゾンビのモデルを描画する
	/// </summary>
	/// <param name="worldMat">プレイヤーのワールド行列</param>
	void Draw(const Matrix4x4& worldMat);

	/// <summary>
	/// 変装を使用できるかどうか
	/// </summary>
	/// <returns>変装中でなく、クールタイムが明けていればtrue</returns>
	bool CanUseDisguise()const { return !IsDisguising() && !IsCoolingDown(); }

	/// <summary>
	/// 変装を使用する
	/// </summary>
	void UseDisguise();

	/// <summary>
	/// 変装の解除
	/// </summary>
	void CancelDisguise();

	/// <summary>
	/// パラメータの設定
	/// </summary>
	/// <param name="disguiseTime">変装の効果時間</param>
	/// <param name="cooldownTime">変装が解けてから、また使えるようになるまでの時間</param>
	void SetParam(float disguiseTime, float cooldownTime);

	/// <summary>
	/// 変装中かどうか
	/// </summary>
	/// <returns></returns>
	bool IsDisguising()const { return disguiseTimer_ > 0.0f; }

	/// <summary>
	/// クールタイム中(変装が解けてから、まだ使えない間)かどうか
	/// </summary>
	bool IsCoolingDown()const { return cooldownTimer_ > 0.0f; }

	/// <summary>
	/// クールタイムの残り時間の取得
	/// </summary>
	float GetCooldownTimer()const { return cooldownTimer_; }

	/// <summary>
	/// クールタイムの長さの取得
	/// </summary>
	float GetCooldownTime()const { return cooldownTime_; }

	/// <summary>
	/// 変装時間の取得
	/// </summary>
	/// <returns></returns>
	float GetDisguiseTimer()const { return disguiseTimer_; }

	/// <summary>
	/// 変装の効果時間の取得
	/// </summary>
	/// <returns>1回の変装で変装していられる時間</returns>
	float GetDisguiseTime()const { return disguiseTime_; }

	/// <summary>
	/// 見た目がゾンビに切り替わっているかどうか
	/// </summary>
	/// <returns>ゾンビの見た目ならtrue</returns>
	bool IsZombieModel()const { return isDisguised_; }

	/// <summary>
	/// このフレームで変装が始まったかどうか
	/// </summary>
	bool IsStarted()const { return isStarted_; }

	/// <summary>
	/// このフレームで変装が解除されたかどうか
	/// </summary>
	bool IsEnded()const { return isEnded_; }

	/// <summary>
	/// 変装用アニメーションの取得
	/// </summary>
	Animation& GetAnimation() { return disguiseAnimation_; }
	const Animation& GetAnimation()const { return disguiseAnimation_; }

	/// <summary>
	/// 変装用モデルのハンドル
	/// </summary>
	int GetModelHandle()const { return disguiseModel_.GetHandle(); }

private:

	//現在のエフェクトハンドル
	int currentEffectHandle_ = -1;

	//変装が解けてから、また使えるようになるまでの時間
	float cooldownTime_ = 30.0f;

	//クールタイムの残り時間
	float cooldownTimer_ = 0.0f;

	//変装の効果時間
	float disguiseTime_ = 10.0f;

	//変装の残り時間
	float disguiseTimer_ = 0.0f;

	//前フレーム変装中だったかどうか
	bool isDisguised_ = false;

	//このフレームで変装が始まった・解除されたかどうか
	bool isStarted_ = false;
	bool isEnded_ = false;

	//変装用モデル
	Model disguiseModel_;

	//変装用アニメーション
	Animation disguiseAnimation_;
};

