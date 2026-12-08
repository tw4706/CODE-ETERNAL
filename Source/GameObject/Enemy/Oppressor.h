#pragma once
#include "EnemyBase.h"
class Oppressor :public EnemyBase
{
public:
	/// <summary>
	/// 使うモデルのパス(先読み用)
	/// </summary>
	static const wchar_t* GetModelPath();

	Oppressor();
	virtual~Oppressor();

	void Init() override;

	/// <summary>
	/// ダメージを受けたときの処理
	/// </summary>
	/// <param name="damage">ダメージ量</param>
	void OnDamage(int damage) override;

	/// <summary>
	/// 怯ませる(ボスはひるませたくないから中身は空にする)
	/// </summary>
	virtual void Stagger()override {};

	/// <summary>
	/// 蹴られても吹っ飛ばない
	/// </summary>
	void OnKicked(const Vector3& kickPos, float speed, float time)override {}

	/// <summary>
	/// フィニッシュできるかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool CanBeFinished()const override { return isDown_; }

	/// <summary>
	/// 最後のフィニッシュかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsLastFinish()const override { return isLastFinish_; }

	/// <summary>
	/// ボスかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsBoss()const override { return true; }

	/// <summary>
	/// 掴み攻撃中かどうか(遠くから走り寄るひっかきが当たったら掴みになる)
	/// </summary>
	virtual bool IsGrab()const override { return attackType_ == AttackType::Claw; }

	/// <summary>
	/// 掴んでいる手の位置
	/// </summary>
	Vector3 GetGrabHandPos()const;

	/// <summary>
	/// 掴んでいるプレイヤーを投げ飛ばす
	/// </summary>
	void ThrowPlayer();

	/// <summary>
	/// ダウンの終了を通知する関数
	/// </summary>
	void OnBossDownEnd();

	/// <summary>
	/// フィニッシュ開始を通知する関数
	/// </summary>
	void OnStartFinished() override;

	/// <summary>
	/// フィニッシュ終了を通知する関数
	/// </summary>
	void OnEndFinished();

	/// <summary>
	/// フィニッシュ攻撃を開始することを伝える関数
	/// </summary>
	virtual void OnFinishApproach()override;

	/// <summary>
	/// 走り出しを止める関数
	/// </summary>
	virtual void OnCancelFinishApproach()override;

	/// <summary>
	/// フィニッシュの連続斬りが1回当たったときの関数(ダウン中ののけぞりをやり直す)
	/// </summary>
	virtual void OnFinishComboHit()override;

	/// <summary>
	/// 起き上がりの終了を通知する関数
	/// </summary>
	void OnEndGetUp();

	/// <summary>
	/// 後ろへ跳ぶ着地点を探す
	/// </summary>
	/// <param name="distance">跳ぶ距離</param>
	/// <param name="landPos">見つかった着地点</param>
	/// <returns>見つかったらtrue</returns>
	bool FindBackJumpLandPos(float distance, Vector3& landPos) const;

	/// <summary>
	/// 後ろへ跳ぶのが終わったことを通知する関数
	/// </summary>
	void OnEndBackJump();

	/// <summary>
	/// デバッグ用のGUIにボスの状態と操作を描く
	/// </summary>
	void DrawDebugBossGui() override;

	/// <summary>
	/// デバッグ用：頼まれた攻撃が終わったときの処理
	/// </summary>
	void OnDebugActionEnd() override { debugForceAttack_ = AttackType::None; }

	/// <summary>
	/// デバッグ用：掴んだまま投げずに止めるかどうか
	/// </summary>
	bool IsDebugHoldGrab()const { return isDebugHoldGrab_; }

protected:

	/// <summary>
	/// 飛ばせる物の一覧を受け取る
	/// </summary>
	void SetThrowObjects(const std::vector<std::shared_ptr<ThrowObject>>* pObjects) override { pThrowObjects_ = pObjects; }

	/// <summary>
	/// ビヘイビアツリーの作成
	/// </summary>
	virtual void BuildBehaviorTree()override;

	/// <summary>
	/// 攻撃が当たったときの処理
	/// </summary>
	/// <param name="target">攻撃が当たった相手</param>
	void OnAttackHit(Character& target) override;

	/// <summary>
	/// はじかれ状態を続ける最大の時間
	/// </summary>
	/// <returns>最大の時間</returns>
	float GetParriedMaxTime() const override;

	/// <summary>
	/// 攻撃が物に当たったときの処理
	/// </summary>
	/// <param name="object">攻撃が当たった物</param>
	void OnAttackHitObject(ThrowObject& object) override;

	/// <summary>
	/// 攻撃を始めたときの処理
	/// </summary>
	void OnAttackStart() override;

	/// <summary>
	/// 投げるオブジェクトを探す
	/// </summary>
	const ThrowObject* FindBlockingObject() const;

private:
	//攻撃の種類
	enum class AttackType
	{
		None,	//なし
		Punch,	//殴り
		Object,	//車
		Claw	//爪(当たったら掴んで投げる)
	};

	/// <summary>
	/// 今の状況に合う攻撃を選ぶ
	/// </summary>
	/// <returns>選んだ攻撃</returns>
	AttackType ChooseAttack() const;

	/// <summary>
	/// 攻撃に合わせて判定の時間を設定する
	/// </summary>
	void ApplyAttackHitTime();

	/// <summary>
	/// スタン値を溜める
	/// </summary>
	/// <param name="amount">溜める量</param>
	void AddStun(float amount);

private:
	//スタン値
	float stunGauge_ = 0.0f;

	//今の殴りで物を飛ばしたかどうか
	bool isObjectLaunched_ = false;

	//ダウン中かどうか
	bool isDown_ = false;

	//フィニッシュ中かどうか
	bool isFinish_ = false;

	//起き上がり中かどうか
	bool isGetUp_ = false;

	//後ろへ跳んでいるかどうか
	bool isBackJump_ = false;

	//今のフィニッシュが最後かどうか
	bool isLastFinish_ = false;

	//終わったフィニッシュの回数
	int finishCount_ = 0;

	//投げられる物の一覧
	const std::vector<std::shared_ptr<ThrowObject>>* pThrowObjects_ = nullptr;

	//今の殴りで狙う物
	const ThrowObject* pBlockObject_ = nullptr;

	//今の攻撃の種類
	AttackType attackType_ = AttackType::None;

	//デバッグ用：次に必ず使う攻撃
	AttackType debugForceAttack_ = AttackType::None;

	//デバッグ用：掴んだまま止める
	bool isDebugHoldGrab_ = false;

	//掴む手のフレーム
	int grabHandFrame_ = -1;
};

