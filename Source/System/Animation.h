#pragma once
#include<string>
#include<array>
#include<vector>
#include<unordered_map>
#include"Vector3.h"

class Animation
{
public:

	//アニメーションの状態
	enum class AnimationState
	{
		None,
		Spawn,
		Idle,
		Walk,
		Run,
		Damage,
		Attack,
		Parry,
		KnifeAttack1,
		KnifeAttack2,
		EnemyAttack,
		ClawAttack,
		Death,
		React,
		LeftWalk,
		RightWalk,
		Aim,
		WalkAim,
		BackWalkAim,
		LeftAim,
		RightAim,
		Reload,
		WalkReload,
		PlayerFinish,
		Stagger,		//怯み
		Down,			//ダウン
		DownHit,		//ダウン中の被弾
		GetUp,			//起き上がり
		Kick,			//蹴り
		Stiffness,		//硬直
		StalkLeft,		//様子見左
		StalkRight,		//様子見右
		KickApproach,
		Charge,			//溜め
		Thrust,			//突き
		Recover,		//戻り
		GrabbedStart,	//掴まれ始め
		GrabbedLoop,	//掴まれ中
		GrabbedKnifeCounter,	//ナイフで反撃
		ShakeOff,	//振り払い
		Scream,		//叫び
		CautionIdle,	//警戒中の待機
		Parried,		//パリィではじかれる
		BossGrabLift,	//ボスの持ち上げ
		BossGrabThrow,	//ボスの投げ
		BossGrabbed,	//ボスに掴まれ中
		Thrown,			//投げ飛ばされ中
		ThrownDown,		//投げ飛ばされて倒れている
		ThrownGetUp,		//投げ飛ばされた後の起き上がり
		BossFall,		//ボス登場の落下中
		BossLand,		//ボス登場の着地
		BossJumpLand,	//ボスのジャンプ後の着地(頭を上げない)
		Knockback,		//吹っ飛びノックバック
		KnockbackGetUp,	//吹っ飛び後の起き上がり
		Standing		//リザルトの立ち姿
	};

	//方向ブレンドの方向
	enum class BlendDir
	{
		Forward,
		Back,
		Left,
		Right
	};

	Animation();
	~Animation();

	void Init(int modelHandle);
	void Update(float deltaTime);

	/// <summary>
	/// アニメーションの現在の時間を取得する
	/// </summary>
	/// <returns>アニメーションの現在時間</returns>
	float GetCurrentAnimTime()const { return currentMotion_.time; }

	/// <summary>
	/// アニメーションの状態を変更します。
	/// </summary>
	/// <param name="state">アニメーションの状態</param>
	/// <param name="animName">変更するアニメーション名</param>
	void ChangeState(AnimationState state, const std::wstring& animName);

	/// <summary>
	/// アニメーションの状態を変更
	/// </summary>
	/// <param name="state">アニメーションの状態</param>
	void ChangeState(AnimationState state);

	/// <summary>
	/// 状態とアニメーション名を紐づけて登録する
	/// </summary>
	/// <param name="state">アニメーションの状態</param>
	/// <param name="animName">対応するアニメーション名</param>
	void RegisterAnimName(AnimationState state, const std::wstring& animName);

	/// <summary>
	/// 移動方向で混ぜ合わせるアニメーションを登録する
	/// </summary>
	/// <param name="state">アニメーションの状態</param>
	/// <param name="forward">前へ移動するアニメーション名</param>
	/// <param name="back">後ろへ移動するアニメーション名</param>
	/// <param name="left">左へ移動するアニメーション名</param>
	/// <param name="right">右へ移動するアニメーション名</param>
	void RegisterBlendSet(AnimationState state, const std::wstring& forward, const std::wstring& back,
		const std::wstring& left, const std::wstring& right);

	/// <summary>
	/// 方向ブレンドの移動方向を設定する
	/// </summary>
	/// <param name="localDir">キャラクターから見た移動方向</param>
	void SetBlendDirection(const Vector3& localDir);

	/// <summary>
	/// アニメーション状態の取得
	/// </summary>
	/// <returns>アニメーション状態</returns>
	AnimationState GetState()const { return currentMotion_.state; }

	/// <summary>
	/// アニメーションの終了を通知する関数
	/// </summary>
	/// <returns>アニメーションが終了したかどうか</returns>
	bool IsEnd()const { return currentMotion_.isEnd; }

	/// <summary>
	/// 方向ブレンドの指定した方向の重みの取得
	/// </summary>
	/// <param name="dir">重みを取得する方向</param>
	/// <returns>その方向に対しての重み(0～1)。方向ブレンドでない場合は前が1、それ以外は0を返す</returns>
	float GetBlendDirWeight(BlendDir dir) const;

	/// <summary>
	/// アニメーションの進み具合の取得
	/// </summary>
	/// <returns>進み具合(0～1)</returns>
	float GetProgress() const;

	/// <summary>
	/// アニメーションの進み具合の設定
	/// </summary>
	/// <param name="progress">進み具合(0～1)</param>
	void SetProgress(float progress);

private:
	//方向ブレンドの方向の数(前・後ろ・左・右)
	static constexpr int kDirNum = 4;

	//モデルにアタッチした1つのアニメーション
	struct Clip
	{
		int animIndex = -1;		//モデル内のアニメーション番号
		int attach = -1;		//アタッチ番号
		float totalTime = 0.0f;	//トータル時間
	};

	//再生の単位
	struct Motion
	{
		AnimationState state = Animation::AnimationState::None;
		std::wstring name;					//アニメーション名
		std::vector<Clip> clips;			//アタッチしているアニメーション

		bool isBlendSet = false;			//方向ブレンドかどうか
		std::array<int, kDirNum> dirToClip = { -1,-1,-1,-1 };	//方向ごとのclipsの番号
		std::array<float, kDirNum> dirWeights = { 1.0f,0.0f,0.0f,0.0f };		//現在の方向ごとの重み
		std::array<float, kDirNum> targetDirWeights = { 1.0f,0.0f,0.0f,0.0f };	//目標の方向ごとの重み
		bool hasDirection = false;			//一度でも方向が設定されたか

		float time = 0.0f;					//再生時間
		float speed = 0.0f;					//再生速度
		bool isLoop = true;					//ループするかどうか
		bool isEnd = false;					//再生が終わったかどうか
		float fadeWeight = 0.0f;			//現在のモーション:切り替えの進み具合(0～1) / 古いモーション:古いモーションの中での割合
	};

	//方向ブレンドの登録内容
	struct BlendSet
	{
		std::array<std::wstring, kDirNum> names;	//前・後ろ・左・右のアニメーション名
	};

	/// <summary>
	/// 新しいモーションの再生を開始する
	/// </summary>
	void StartMotion(Motion&& next);

	/// <summary>
	/// 状態に応じた再生速度とループ設定を決める
	/// </summary>
	void DecidePlaySettings(AnimationState state, float& speed, bool& isLoop)const;

	/// <summary>
	/// モーションの再生時間を進めてモデルに反映する
	/// </summary>
	void AdvanceTime(Motion& motion, float deltaTime);

	/// <summary>
	/// 方向ブレンドの重みを目標に近づける
	/// </summary>
	void UpdateDirWeights(Motion& motion, float deltaTime);

	/// <summary>
	/// 各アニメーションの重みを計算してモデルに反映する
	/// </summary>
	void ApplyBlendRates();

	/// <summary>
	/// モーションがアタッチしているアニメーションをすべてデタッチする
	/// </summary>
	void DetachMotion(Motion& motion);

	/// <summary>
	/// モーション内の各アニメーションの重みを求める
	/// </summary>
	std::vector<float> CalcClipWeights(const Motion& motion)const;

private:
	int modelHandle_;											//モデルハンドル
	float blendDuration_;										//切り替えにかける時間

	Motion currentMotion_;										//現在のモーション
	std::vector<Motion> fadingMotions_;							//フェードアウト中のモーション

	std::unordered_map<AnimationState, std::wstring>animNames_;	//状態ごとのアニメーション名
	std::unordered_map<AnimationState, BlendSet>blendSets_;		//状態ごとの方向ブレンド
};
