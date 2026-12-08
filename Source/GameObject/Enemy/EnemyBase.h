#pragma once
#include "Character.h"
#include "BehaviorTree/BTNode.h"
#include "PathFind/PathFollower.h"
#include "PathFind/AStarPathFinder.h"
#include "PathFind/FunnelPathSmoother.h"
#include "BehaviorTree/EnemyAIContext.h"
#include "EnemyParam.h"
#include "EnemyHitBoxes.h"
#include "NoiseBoard.h"
#include <memory>
#include <string>

class Player;
class NavMesh;
class Collider;
class EnemyAttackManager;
class EnemyBase :public Character
{
public:

	//敵の巡回状態
	enum class EnemyPatrolState
	{
		Orbit,//周回
		Return//往復
	};

	//何で倒されたか
	enum class HitType
	{
		Other,		//投げた物など
		Shot,		//体への射撃
		HeadShot,	//頭への射撃
		Knife,		//ナイフ
		Kick		//蹴り
	};

	EnemyBase();
	virtual ~EnemyBase();

	void Init() override;
	void Update() override;
	void Draw() override;

	/// <summary>
	/// 影用の描画。隠れているときは影も出さない
	/// </summary>
	void DrawShadow() override { if (!isHidden_) Character::DrawShadow(); }

	/// <summary>
	/// 敵の種類ごとのパラメータの設定(Initより前に呼ぶ)
	/// </summary>
	/// <param name="param">EnemyParam.csvから読み込んだパラメータ</param>
	void SetParam(const EnemyParam& param) { param_ = param; }

	/// <summary>
	/// 狙うプレイヤーの設定
	/// </summary>
	/// <param name="pPlayer">プレイヤー</param>
	void SetPlayer(const std::shared_ptr<Player>& pPlayer) { blackboard_.targetPlayer = pPlayer; }

	/// <summary>
	/// 視線の判定に使うステージのモデルハンドルの設定
	/// </summary>
	/// <param name="stageModelHandle">ステージのモデルハンドル</param>
	void SetStageModelHandle(int stageModelHandle) { stageModelHandle_ = stageModelHandle; }

	/// <summary>
	/// ナビメッシュの設定
	/// </summary>
	/// <param name="navMesh">ナビメッシュ</param>
	void SetNavMesh(const NavMesh* navMesh) { navMesh_ = navMesh; }

	/// <summary>
	/// 攻撃マネージャーの設定
	/// </summary>
	/// <param name="attackManager"></param>
	void SetAttackManager(EnemyAttackManager* attackManager) { attackManager_ = attackManager; }

	/// <summary>
	/// Blackboardの取得
	/// </summary>
	/// <returns>Blackboard</returns>
	const EnemyAIContext& GetBlackboard() const { return blackboard_; }

	/// <summary>
	/// パラメータの取得
	/// </summary>
	const EnemyParam& GetParam() const { return param_; }

	/// <summary>
	/// 音を聞く(一番強い音をブラックボードに入れる)
	/// </summary>
	/// <param name="noises">今フレームに出た音の一覧</param>
	void Hear(const std::vector<NoiseBoard::Noise>& noises);

	/// <summary>
	/// 音に反応する、状態を変更する
	/// </summary>
	void ReactNoise();

	/// <summary>
	/// 視線が通っているか判定
	/// </summary>
	/// <param name="start">視線の始点(足元の座標)</param>
	/// <param name="end">視線の終点(足元の座標)</param>
	/// <param name="eyeHeight">足元から目の高さまでのオフセット</param>
	bool HasLineOfSight(const Vector3& start, const Vector3& end, float eyeHeight = 50.0f) const;

	/// <summary>
	/// 攻撃を開始時にステートから呼ぶ
	/// </summary>
	virtual void OnAttackStart();

	/// <summary>
	/// 攻撃中のロックだけ始める(攻撃判定は出さない)
	/// </summary>
	void StartAttackLock();

	/// <summary>
	/// 攻撃が終了時にステートから呼ぶ
	/// </summary>
	virtual void OnAttackEnd();

	/// <summary>
	/// 噛みつけるかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsGrab()const { return false; }

	/// <summary>
	/// フィニッシュできるかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool CanBeFinished()const { return false; }

	/// <summary>
	/// 最後のフィニッシュかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsLastFinish()const { return false; }

	/// <summary>
	/// フィニッシュ開始を通知する関数
	/// </summary>
	virtual void OnStartFinished() {}

	/// <summary>
	/// 走り出しを伝える関数
	/// </summary>
	virtual void OnFinishApproach() {}

	/// <summary>
	/// 走り出しを止める関数
	/// </summary>
	virtual void OnCancelFinishApproach() {}

	/// <summary>
	/// フィニッシュの連続斬りが1回当たったときの関数
	/// </summary>
	virtual void OnFinishComboHit() {}

	/// <summary>
	/// ボスかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsBoss()const { return false; }

	/// <summary>
	/// 頭の上に、気づきかけている度合いと見つけた瞬間の「！」を画面に描く
	/// HUDと同じく、3Dの描画が終わってから呼ぶ
	/// </summary>
	void DrawAlertMarker() const;

	/// <summary>
	/// 走り出しが伝わっているかどうか
	/// </summary>
	/// <returns></returns>
	bool IsFinishApproach()const { return isFinishApproach_; }

	/// <summary>
	/// 最後に見たプレイヤーの位置の方を向く
	/// </summary>
	/// <param name="isImmediate">trueならすぐ向く、falseなら少しずつ向く</param>
	void RotateToPlayer(bool isImmediate);

	/// <summary>
	/// 今向いている方向へ指定の速さで進む
	/// </summary>
	/// <param name="speed">進む速さ</param>
	void MoveForward(float speed);

	/// <summary>
	/// ダメージ状態終了時にステートから呼ぶ
	/// </summary>
	virtual void OnDamageEnd();

	/// <summary>
	/// 体力が0になったら死亡ステートに切り替える
	/// </summary>
	void OnDeath() override;

	/// <summary>
	/// 経路をリクエストする
	/// </summary>
	void RequestPath(const Vector3& goalPos);

	/// <summary>
	/// 現在の位置からターゲットとなる座標の取得
	/// </summary>
	/// <returns>ターゲットとなる座標</returns>
	Vector3 GetPathTarget();

	/// <summary>
	/// 経路を進み終えたかどうか
	/// </summary>
	/// <returns>完了していればtrue、そうでない場合はfalseを返す</returns>
	bool IsPathFinished()const { return pathFollower_.IsPathFinished(); }

	/// <summary>
	/// 目標に向かって移動する
	/// </summary>
	/// <param name="targetPos">目標の位置</param>
	void MoveToTarget(const Vector3& targetPos);

	/// <summary>
	/// 巡回ルートの設定
	/// </summary>
	/// <param name="patrolPoints">巡回するポイントの配列</param>
	/// <param name="patrolState">巡回状態</param>
	void SetPatrolRoute(const std::vector<Vector3>& patrolPoints, EnemyPatrolState patrolState);

	/// <summary>
	/// 巡回ルートを持っているかどうか
	/// </summary>
	/// <returns>巡回ポイントを1つ以上持っていれば true,そうでなければfalseを返す</returns>
	bool HasPatrolRoute()const { return !patrolPoints_.empty(); }

	/// <summary>
	/// 巡回ポイントの数を取得
	/// </summary>
	/// <returns>巡回ポイントの数</returns>
	int GetPatrolPointNum()const { return static_cast<int>(patrolPoints_.size()); }

	/// <summary>
	/// 今向かっている巡回ポイントを取得
	/// </summary>
	/// <returns></returns>
	Vector3 GetCurrentPatrolPoint()const;

	/// <summary>
	/// 次の巡回ポイントに進める
	/// </summary>
	void NextPatrolPoint();

	/// <summary>
	/// 頭のコライダーかどうか
	/// </summary>
	/// <param name="pCollider">コライダー(レイキャストで当たったコライダー)</param>
	/// <returns>頭のコライダーならtrue</returns>
	bool IsHeadCollider(const Collider* pCollider)const;

	/// <summary>
	/// 頭の位置の取得
	/// </summary>
	/// <returns>頭のコライダーの中心。頭のコライダーがなければ足元の座標</returns>
	Vector3 GetHeadPos()const;

	/// <summary>
	/// 首の位置の取得
	/// </summary>
	/// <returns>首のフレームの位置。首のフレームがなければ頭の位置</returns>
	Vector3 GetNeckPos()const;

	/// <summary>
	/// 死んだ後に黒く溶ける見た目の設定
	/// </summary>
	/// <param name="darkRate">黒さ(0～1)</param>
	/// <param name="sinkDepth">床に沈める深さ</param>
	/// <param name="fadeRate">透ける割合(0～1)</param>
	void SetMelt(float darkRate, float sinkDepth, float fadeRate);

	/// <summary>
	/// 噛みつき中に、頭がプレイヤーの首の前に来るよう描画位置をずらす
	/// </summary>
	void UpdateBiteOffset();

	/// <summary>
	/// ダメージを受けたときの処理
	/// </summary>
	/// <param name="damage">ダメージ量</param>
	void OnDamage(int damage) override;

	/// <summary>
	/// 怯ませる
	/// </summary>
	virtual void Stagger();

	/// <summary>
	/// 怯みが終わったときにステートから呼ぶ
	/// </summary>
	void OnStaggerEnd() { blackboard_.isStaggered = false; }

	/// <summary>
	/// パリィされたときの処理(攻撃をやめてはじかれ状態にする)
	/// </summary>
	virtual void OnParried();

	/// <summary>
	/// はじかれ終わったときにステートから呼ぶ
	/// </summary>
	void OnParriedEnd() { blackboard_.isParried = false; }

	/// <summary>
	/// はじかれ状態を続ける最大の時間(アニメーションが長くてもここで切り上げる)
	/// </summary>
	/// <returns>最大の時間</returns>
	virtual float GetParriedMaxTime() const;

	/// <summary>
	/// ノックバックさせる
	/// </summary>
	/// <param name="pushPos">押し出し元の位置</param>
	void Knockback(const Vector3& pushPos);

	/// <summary>
	/// 蹴られたときに吹っ飛ぶ(倒れた敵は飛ばない)
	/// </summary>
	/// <param name="kickPos">蹴った位置</param>
	/// <param name="speed">吹っ飛ぶ初速</param>
	/// <param name="time">滑る時間</param>
	virtual void OnKicked(const Vector3& kickPos, float speed, float time);

	/// <summary>
	/// ノックバックが終わったときにステートから呼ぶ
	/// </summary>
	void OnKnockbackEnd() { blackboard_.isKnockedBack = false; }

	/// <summary>
	/// ノックバックする向きの取得
	/// </summary>
	const Vector3& GetKnockbackDir()const { return knockbackDir_; }

	/// <summary>
	/// ノックバックの初速と滑る時間の取得
	/// </summary>
	float GetKnockbackSpeed()const { return knockbackSpeed_; }
	float GetKnockbackTime()const { return knockbackTime_; }

	/// <summary>
	/// 攻撃のクールタイムを始める
	/// </summary>
	void StartAttackCooldown() { blackboard_.attackCooldown = param_.attackCooldown; }

	/// <summary>
	/// 叫び中かどうかの設定
	/// </summary>
	/// <param name="isScreaming">叫び中ならtrue</param>
	void SetScreaming(bool isScreaming) { blackboard_.isScreaming = isScreaming; }

	/// <summary>
	/// 見失った位置を調べている途中かどうかの設定
	/// </summary>
	/// <param name="isSearching">調べている途中ならtrue</param>
	void SetSearching(bool isSearching) { blackboard_.isSearching = isSearching; }

	/// <summary>
	/// 怯み中かどうか
	/// </summary>
	bool IsStaggered()const { return blackboard_.isStaggered; }

	/// <summary>
	/// 追跡中か
	/// </summary>
	bool IsAlert()const { return blackboard_.isAlert; }

	/// <summary>
	/// 倒されてまだ数えていないかどうか
	/// </summary>
	/// <returns></returns>
	bool CountKill();

	/// <summary>
	/// 次に受けるダメージが何によるものかを設定する(OnDamageの直前に呼ぶ)
	/// </summary>
	void SetHitType(HitType type) { nextHitType_ = type; }

	/// <summary>
	/// 何で倒されたかの取得
	/// </summary>
	HitType GetKillType()const { return killType_; }

	/// <summary>
	/// 視界に関係なく、常にプレイヤーを追うようにする
	/// 変装中は追わない
	/// </summary>
	void SetAlwaysChase(bool isAlwaysChase) { isAlwaysChase_ = isAlwaysChase; }

	/// <summary>
	/// 登場まで隠して止めておくかどうか
	/// </summary>
	void SetHidden(bool isHidden);

	/// <summary>
	/// 登場まで隠して止めているかどうか
	/// </summary>
	bool IsHidden() const { return isHidden_; }

	/// <summary>
	/// プレイヤーに気づかないようにするかどうか(巡回は続ける)
	/// </summary>
	void SetDormant(bool isDormant) { isDormant_ = isDormant; }

	/// <summary>
	/// アニメーションだけ更新する(演出用)
	/// </summary>
	void UpdateAnimationOnly();

	/// <summary>
	/// デバッグ用：プレイヤーに気づかず待機させるかどうか
	/// </summary>
	void SetDebugIdle(bool isDebugIdle) { isDebugIdle_ = isDebugIdle; }

	/// <summary>
	/// デバッグ用：待機中の敵に1回だけ攻撃させる
	/// </summary>
	void RequestDebugAction();

	/// <summary>
	/// デバッグ表示の名前の設定・取得
	/// </summary>
	void SetDebugName(const std::string& name) { debugName_ = name; }
	const std::string& GetDebugName() const { return debugName_; }

	/// <summary>
	/// デバッグ用のGUIに敵の情報を描く
	/// </summary>
	void DrawDebugGui();

	/// <summary>
	/// 敵の一覧表に、この敵の1行を描く
	/// 列は 名前・ステート・HP・見えているか・発見ゲージ・発見済み・攻撃中・距離 の順
	/// GameSceneで作った表の中で呼ぶ
	/// </summary>
	void DrawDebugSummaryRow();

	/// <summary>
	/// デバッグ用のGUIにボス専用の情報と操作を描く(ボス以外は何も描かない)
	/// </summary>
	virtual void DrawDebugBossGui() {}

	/// <summary>
	/// デバッグ用：待機中なら気づいていない状態に、攻撃を頼まれていれば攻撃できる状態にする
	/// </summary>
	void ApplyDebugIdle(float deltaTime);

	/// <summary>
	/// デバッグ用：頼まれた攻撃が終わったときの処理
	/// </summary>
	virtual void OnDebugActionEnd() {}

	/// <summary>
	/// 投げるオブジェクトの設定
	/// </summary>
	/// <param name="pObjects"></param>
	virtual void SetThrowObjects(const std::vector<std::shared_ptr<ThrowObject>>* pObjects) {}

protected:

	/// <summary>
	/// 攻撃がプレイヤーに当たったときの処理
	/// </summary>
	/// <param name="target">攻撃が当たった相手</param>
	void OnAttackHit(Character& target) override;

	/// <summary>
	/// 指定した種類のステートに切り替え
	/// </summary>
	/// <typeparam name="T">切り替え先のステート</typeparam>
	template<class T>
	void ChangeStateTo()
	{
		//すでにその状態に入っていたら何もしない
		if (std::dynamic_pointer_cast<T>(pCurrentState_) != nullptr)return;

		auto pSelf = std::static_pointer_cast<EnemyBase>(shared_from_this());
		ChangeState(std::make_shared<T>(pSelf));
	}

	/// <summary>
	/// ビヘイビアツリーの作成
	/// </summary>
	virtual void BuildBehaviorTree();

	/// <summary>
	/// 攻撃のステートに切り替える
	/// </summary>
	virtual void ChangeToAttackState();

	/// <summary>
	/// Blackboardの情報を毎フレーム更新
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	void UpdateBlackboard(float deltaTime);

	/// <summary>
	/// ノックバックの向き・初速・時間の設定
	/// </summary>
	void SetKnockbackParam(const Vector3& pushPos, float speed, float time);
private:

	/// <summary>
	/// 音を聞こえた位置のずれ
	/// </summary>
	/// <param name="hearPos">聞こえた座標</param>
	/// <returns></returns>
	Vector3 GuessNoisePos(const Vector3& hearPos)const;

	/// <summary>
	/// うめき声をランダムな間隔で鳴らす
	/// </summary>
	void UpdateGroan(float deltaTime);

	/// <summary>
	/// 気づかない間はプレイヤーを見失った状態にする
	/// </summary>
	void ApplyDormant();

	//次のうめき声までの時間(負なら未設定)
	float groanTimer_ = -1.0f;

protected:
	//ステージのモデルハンドル
	int stageModelHandle_ = -1;

	//敵の種類ごとに変えるパラメータ
	EnemyParam param_;

	//巡回ポイントの配列
	std::vector<Vector3>patrolPoints_;

	//今向かっているポイント
	int patrolIndex_ = 0;

	//今の巡回している向き
	//往復で進む方向1で次、-1で前
	int patrolDir_ = 1;

	//巡回状態
	EnemyPatrolState patrolState_ = EnemyPatrolState::Orbit;

	//ツリーの根底
	std::unique_ptr<BTNode> pRootNode_;

	//ビヘイビアツリーが判断に使う情報
	EnemyAIContext blackboard_;

	//視界に関係なく常にプレイヤーを追うかどうか
	bool isAlwaysChase_ = false;

	//登場まで隠して止めておくかどうか
	bool isHidden_ = false;

	//プレイヤーに気づかないかどうか
	bool isDormant_ = false;

	//見つけた瞬間の「！」を出している残りの時間
	float alertMarkerTimer_ = 0.0f;

	//前のフレームで発見済みだったか
	bool wasAlertForMarker_ = false;

	//デバッグ用：プレイヤーに気づかず待機するかどうか
	bool isDebugIdle_ = false;

	//デバッグ用：頼まれた攻撃をしている途中かどうか
	bool isDebugActing_ = false;

	//デバッグ用：頼まれた攻撃が始まったかどうか
	bool isDebugActionStarted_ = false;

	//デバッグ用：頼まれた攻撃を始めてからの時間
	float debugActionTimer_ = 0.0f;

	//まだ倒れてないかどうか
	bool isKillNotCounted_ = false;

	//溶けて床に沈んだ深さ
	float meltSink_ = 0.0f;

	//噛みつきの割合
	float biteRate_ = 0.0f;

	//噛みつき中のオフセット
	Vector3 biteOffset_ = { 0.0f,0.0f,0.0f };

	//次に受けるダメージの種類
	HitType nextHitType_ = HitType::Other;

	//倒されたときのダメージの種類
	HitType killType_ = HitType::Other;

	//フィニッシュ攻撃が伝わっているかどうか
	bool isFinishApproach_ = false;

	//経路探索
	PathFollower pathFollower_;

	//A*アルゴリズム
	AStarPathFinder pathFinder_;

	//経路を曲がり角だけにする
	FunnelPathSmoother funnel_;

	//ナビメッシュ
	const NavMesh* navMesh_ = nullptr;

	//攻撃マネージャー
	EnemyAttackManager* attackManager_ = nullptr;

	//ノックバックする向き
	Vector3 knockbackDir_ = { 0.0f,0.0f,0.0f };

	//ノックバックの初速と滑る時間
	float knockbackSpeed_ = 0.0f;
	float knockbackTime_ = 0.0f;

	//部位ごとの当たり判定
	EnemyHitBoxes hitBoxes_;

	//デバッグ表示の名前
	std::string debugName_;
};

