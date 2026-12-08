#pragma once
#include "Model.h"
#include "Character.h"
#include "../System/Animation.h"
#include "Matrix4x4.h"
#include "Player/Disguise.h"
#include "Player/PlayerParam.h"
#include "Weapon/LaserSight.h"
#include "FontHandle.h"
#include "Player/MashPrompt.h"
#include "NoiseBoard.h"
#include "EffectManager.h"
#include "SoundManager.h"

class Pistol;
class Knife;
class Bullet;
class Physics;
class StateBase;
class PlayerCamera;
class EnemyBase;
class Player :public Character
{
public:
	/// <summary>
	/// 使うモデルのパス
	/// </summary>
	static const wchar_t* GetModelPath();

	Player();
	~Player() override;

	void Init() override;
	void Update() override;
	void Draw() override;

	/// <summary>
	/// 影用の描画。透明度やデバッグ表示は触らず、モデルと武器だけ描く
	/// </summary>
	void DrawShadow() override;

	virtual void OnBeforeDraw()override;

	/// <summary>
	/// パラメータの設定(Initより前に呼ぶ)
	/// </summary>
	/// <param name="param">PlayerParam.csvから読み込んだパラメータ</param>
	void SetParam(const PlayerParam& param) { param_ = param; }

	/// <summary>
	/// パラメータの取得(ステートから速さの倍率などを読むため)
	/// </summary>
	const PlayerParam& GetParam()const { return param_; }

	/// <summary>
	/// 弾が生成される関数
	/// </summary>
	void Shoot();

	/// <summary>
	/// 弾の追加
	/// </summary>
	/// <param name="ammo">追加の弾</param>
	void AddReserveAmmo(int ammo);

	/// <summary>
	/// 持っている弾の合計(マガジンと予備)の取得。次のステージへ持ち越すのに使う
	/// </summary>
	int GetTotalAmmo()const;

	/// <summary>
	/// 持っている弾の合計から弾数を設定する。前のステージから持ち越すのに使う(Initのあとに呼ぶ)
	/// </summary>
	/// <param name="totalAmmo">マガジンと予備を合わせた弾数</param>
	void SetTotalAmmo(int totalAmmo);

	/// <summary>
	/// カメラの注視点を取得
	/// </summary>
	Vector3 GetCameraTarget()const;

	/// <summary>
	/// 首の位置を取得
	/// </summary>
	Vector3 GetNeckPos()const;

	/// <summary>
	/// ナイフの血のエフェクトを再生する
	/// </summary>
	/// <param name="pos">再生するワールド座標</param>
	/// <param name="dir">血が飛ぶ向き</param>
	/// <param name="footPos">血だまりを出す足元の座標</param>
	void PlayKnifeBlood(const Vector3& pos, const Vector3& dir, const Vector3& footPos);

	/// <summary>
	/// プレイヤーが攻撃を受けた血のエフェクトを再生する
	/// </summary>
	void PlayPlayerBlood();

	/// <summary>
	/// 床に血だまりを出す
	/// </summary>
	/// <param name="footPos">足元の座標</param>
	/// <param name="dir">血が飛んだ向き</param>
	void PlayBloodFloor(const Vector3& footPos, const Vector3& dir) const;

	/// <summary>
	/// カメラの設定
	/// </summary>
	/// <param name="pCamera">カメラ</param>
	void SetCamera(PlayerCamera* pCamera) { pCamera_ = pCamera; }

	/// <summary>
	/// 物理挙動の設定
	/// </summary>
	/// <param name="physics">物理挙動のポインタ</param>
	void SetPhysics(Physics* physics) { physics_ = physics; }

	/// <summary>
	/// 銃を表示するかどうかの設定
	/// </summary>
	/// <param name="isDisplay">表示するかどうか</param>
	void SetIsDisplayPistol(bool isDisplay) { isDisplayPistol_ = isDisplay; }

	/// <summary>
	/// エイム中かどうか
	/// </summary>
	/// <returns></returns>
	bool IsAiming()const;

	/// <summary>
	/// 変装中に走行中かどうか
	/// </summary>
	/// <returns></returns>
	bool IsZombieRunning()const;

	/// <summary>
	/// カメラの取得
	/// </summary>
	/// <returns>カメラのポインタを返す</returns>
	PlayerCamera* GetCamera() const { return pCamera_; }

	/// <summary>
	/// 今掴んでいる敵の取得
	/// </summary>
	/// <returns></returns>
	std::shared_ptr<Character>GetGrabber()const { return pGrabber_.lock(); }

	/// <summary>
	/// 掴んでいる敵の削除
	/// </summary>
	void ClearGrabber() { pGrabber_.reset(); }

	/// <summary>
	/// 射撃用のレイの始点(銃口)と終点を取得
	/// カメラからのレイで狙っている点を求め、銃口からその点へ向かうレイを作る
	/// </summary>
	/// <param name="start">開始</param>
	/// <param name="end">終了</param>
	void GetAimRay(Vector3& start, Vector3& end)const;

	/// <summary>
	/// カメラから画面中央に向かってレイを飛ばし、狙っている点を求める
	/// </summary>
	/// <returns>狙っている点</returns>
	Vector3 CalcAimPoint()const;

	/// <summary>
	/// 構えている間、銃口から狙っている点までレーザーサイトのエフェクトを表示する
	/// </summary>
	void UpdateLaserSight();

	/// <summary>
	/// モデルの行列とエイムの傾きを今のフレームに合わせ、武器の行列を更新する
	/// </summary>
	void UpdateWeaponMatrix();

	/// <summary>
	/// レーザーサイトのエフェクトを止める
	/// </summary>
	void StopLaserSight();

	/// <summary>
	/// 撃てるかどうか(弾が残っているか)
	/// </summary>
	bool CanShoot()const;

	/// <summary>
	/// リロードできるかどうか
	/// </summary>
	bool CanReload()const;

	/// <summary>
	/// リロードする
	/// </summary>
	void Reload();

	/// <summary>
	/// 変装中かどうか
	/// </summary>
	/// <returns></returns>
	bool IsZombieModel()const { return pDisguise_->IsZombieModel(); }

	/// <summary>
	/// 変装解除(ステートから呼び出すため)
	/// </summary>
	void CancelDisguise()const { pDisguise_->CancelDisguise(); }

	/// <summary>
	/// 変装できなくする(変装できないエリアにいる間)
	/// </summary>
	/// <param name="isBlocked">trueなら変装ボタンを押しても変装しない</param>
	void SetDisguiseBlocked(bool isBlocked) { isDisguiseBlocked_ = isBlocked; }

	/// <summary>
	/// 操作を止めて立ち止まらせるかどうか(攻撃やよろけなどは最後まで続ける)
	/// </summary>
	void SetInputLock(bool isLock) { isInputLock_ = isLock; }

	/// <summary>
	/// 変装の取得(HUDの表示用)
	/// </summary>
	const Disguise& GetDisguise()const { return *pDisguise_; }

	/// <summary>
	/// 銃の取得(HUDの表示用)
	/// </summary>
	const Pistol* GetPistol()const { return pPistol_.get(); }

	/// <summary>
	/// 連打の表示の設定(連打を受け付けるステートから毎フレーム呼ぶ)
	/// </summary>
	void SetMashPrompt(const MashPrompt& prompt) { mashPrompt_ = prompt; }

	/// <summary>
	/// 連打の表示を消す
	/// </summary>
	void ClearMashPrompt() { mashPrompt_ = MashPrompt(); }

	/// <summary>
	/// 連打の表示の取得(HUDの表示用)
	/// </summary>
	const MashPrompt& GetMashPrompt()const { return mashPrompt_; }

	/// <summary>
	/// 蹴りを出せるかどうか
	/// </summary>
	bool CanKick()const;

	/// <summary>
	/// フィニッシュ攻撃を出せるかどうか
	/// </summary>
	bool CanFinish()const;

	/// <summary>
	/// パリぃを出せるかどうか
	/// </summary>
	bool CanParry()const;

	/// <summary>
	/// 蹴りの開始
	/// </summary>
	void StartKick();

	/// <summary>
	/// 相手の方を向いて走り寄る
	/// </summary>
	/// <param name="targetPos">相手の位置</param>
	/// <param name="stopDistance">止まる距離</param>
	/// <returns>止まる距離まで近づいたらtrue</returns>
	bool RunToTarget(const Vector3& targetPos, float stopDistance);

	/// <summary>
	/// 相手の方をすぐに向く
	/// </summary>
	/// <param name="targetPos">相手の位置</param>
	void FaceTarget(const Vector3& targetPos);

	/// <summary>
	/// 蹴りの攻撃の開始(走り寄りが終わって蹴るときに呼ぶ)
	/// 蹴る相手の方を向いて攻撃を始める
	/// </summary>
	void StartKickAttack();

	/// <summary>
	/// 蹴る相手の取得
	/// </summary>
	/// <returns>怯ませた敵。いなければnullptr</returns>
	std::shared_ptr<EnemyBase> GetKickTarget()const;

	/// <summary>
	/// フィニッシュの開始
	/// </summary>
	void StartFinish();

	/// <summary>
	/// フィニッシュする相手の取得
	/// </summary>
	/// <returns>最後に攻撃を当てた敵。いなければnullptr</returns>
	std::shared_ptr<EnemyBase> GetFinishTarget()const;

	/// <summary>
	/// フィニッシュの終了
	/// </summary>
	void EndFinish();

	/// <summary>
	/// 蹴りの終了
	/// </summary>
	void EndKick();

	/// <summary>
	/// パリィの成立受付中かどうかの設定(パリィのステートから毎フレーム呼ぶ)
	/// </summary>
	/// <param name="isAccept">受付中ならtrue</param>
	void SetParryAccept(bool isAccept) { isParryAccept_ = isAccept; }

	/// <summary>
	/// 被弾中かどうかの設定(被弾のステートから呼ぶ)
	/// </summary>
	/// <param name="isDamaged">被弾中ならtrue</param>
	void SetDamaged(bool isDamaged) { isDamaged_ = isDamaged; }

	/// <summary>
	/// ダメージを受けたときの処理
	/// パリィの受付中ならパリィ成立としてダメージを受けない
	/// </summary>
	/// <param name="damage">受けるダメージ</param>
	void OnDamage(int damage) override;

	/// <summary>
	/// 体力が0になったときの処理
	/// </summary>
	void OnDeath() override;

	/// <summary>
	/// 声を出す(変装中は出さない)
	/// </summary>
	void PlayVoice(SoundManager::VoiceType type) const;

	/// <summary>
	/// モデルのフレーム番号を取得してそのフレーム番号を始点に回転させる
	/// </summary>
	/// <param name="frameIndex"></param>
	/// <param name="angle"></param>
	void RotateToPitch(int frameIndex, float angle);

	/// <summary>
	/// 透明度の計算
	/// </summary>
	float CalcOpacityRate();

	/// <summary>
	/// 攻撃された人を呼ぶ関数
	/// </summary>
	/// <param name="attacker">攻撃してきたキャラクター</param>
	virtual void OnAttacked(Character& attacker)override;

	/// <summary>
	/// パリィ中かどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsParrying() const override { return isParryAccept_ && !isFinishing_; }

	/// <summary>
	/// フィニッシュ中かどうか
	/// </summary>
	bool IsFinishing() const { return isFinishing_; }

	/// <summary>
	/// フィニッシュ攻撃を受けるものの設定
	/// </summary>
	/// <param name="pTarget"></param>
	void SetFinishTarget(std::shared_ptr<EnemyBase> pTarget) { pFinishTarget_ = pTarget; }

	/// <summary>
	/// 蹴りの相手の設定
	/// </summary>
	void SetKickTarget(std::shared_ptr<EnemyBase> pTarget) { pTarget_ = pTarget; }

	/// <summary>
	/// 掴まれているかどうか
	/// </summary>
	/// <returns></returns>
	bool IsGrabbed() const { return !pGrabber_.expired(); }

	/// <summary>
	/// 被弾してよろけているかどうか
	/// </summary>
	bool IsDamaged() const { return isDamaged_; }

	/// <summary>
	/// 投げ飛ばされている間など、蹴り・パリィ・フィニッシュの割り込みを止める
	/// </summary>
	void SetActionLock(bool isLock) { isActionLock_ = isLock; }

	/// <summary>
	/// のけぞらずにダメージだけ受ける
	/// </summary>
	/// <param name="damage">受けるダメージ</param>
	void ApplyDamageOnly(int damage) { Character::OnDamage(damage); }

	/// <summary>
	/// 描画するときだけモデルをずらす量
	/// </summary>
	const Vector3& GetDrawOffset() const { return drawOffset_; }
	void SetDrawOffset(const Vector3& offset) { drawOffset_ = offset; }

	/// <summary>
	/// 首の位置が手の位置にくるようにモデルをずらす
	/// </summary>
	/// <param name="handPos">掴んでいる手の位置</param>
	void FollowGrabHand(const Vector3& handPos);

	/// <summary>
	/// ボスに投げ飛ばされたときの処理
	/// </summary>
	/// <param name="dir">飛ばされる向き</param>
	/// <param name="damage">受けるダメージ</param>
	void OnBossThrown(const Vector3& dir, int damage);

	/// <summary>
	/// デバッグ用：掴まれていなくても投げ飛ばされる
	/// </summary>
	/// <param name="dir">飛ばされる向き</param>
	void DebugThrown(const Vector3& dir);

	/// <summary>
	/// 最後に投げ飛ばされた距離
	/// </summary>
	float GetLastThrownDistance() const { return lastThrownDistance_; }
	void SetLastThrownDistance(float distance) { lastThrownDistance_ = distance; }

	/// <summary>
	/// 音のイベントを出す先の設定
	/// </summary>
	void SetNoiseBoard(NoiseBoard* pNoiseBoard) { pNoiseBoard_ = pNoiseBoard; }

	/// <summary>
	/// 床の血だまりを出すか(ボス戦では出さない)
	/// </summary>
	void SetBloodFloorEnabled(bool isEnabled) { isBloodFloorEnabled_ = isEnabled; }

	/// <summary>
	/// 敵に聞こえる音を出す
	/// </summary>
	/// <param name="radius">届く距離</param>
	/// <param name="type">音の種類</param>
	void EmitNoise(float radius, NoiseBoard::NoiseType type);

	/// <summary>
	/// 歩き・走りのステートの間だけ足音を鳴らす
	/// </summary>
	void UpdateFootstep();

	/// <summary>
	/// 足音を止める
	/// </summary>
	void StopFootstep();

protected:
	/// <summary>
	/// ナイフ攻撃が敵に当たったときの処理
	/// </summary>
	/// <param name="target">攻撃が当たった相手</param>
	void OnAttackHit(Character& target) override;

	/// <summary>
	/// ステートから操作するアニメーションの取得
	/// 変装中はゾンビのアニメーションを返す
	/// </summary>
	Animation& GetCurrentAnimation() override;
	const Animation& GetCurrentAnimation()const override;

private:
	/// <summary>
	/// 変装の更新
	/// </summary>
	void UpdateDisguise();

	/// <summary>
	/// 操作を止めている間、動き回る状態なら立ち止まらせる
	/// </summary>
	/// <returns>立ち止まらせたらtrue(ステートの更新はしない)</returns>
	bool ApplyInputLock();

	/// <summary>
	/// 足が着いた瞬間に足音を1回鳴らす
	/// </summary>
	void UpdateStepSound();

	/// <summary>
	/// 蹴りの入力を受け付ける
	/// どのステートからでも蹴れるよう、ステートの更新より前に呼ぶ
	/// </summary>
	void UpdateKickInput();

	/// <summary>
	/// パリィの入力を受け付ける
	/// ステートの更新より前に呼ぶ
	/// </summary>
	void UpdateParryInput();

	/// <summary>
	/// パリィが成立したときの処理
	/// 武器を持つ手の位置にパリィのエフェクトを再生する
	/// </summary>
	void OnParrySuccess();

	/// <summary>
	/// 敵に攻撃が当たった位置に血のヒットエフェクトを再生する
	/// </summary>
	/// <param name="pos">再生するワールド座標</param>
	/// <param name="dir">攻撃が進む向き(エフェクトの+Zをこの向きに合わせる)</param>
	/// <param name="footPos">血だまりを出す足元の座標</param>
	/// <param name="type">再生するエフェクト</param>
	void PlayBloodHit(const Vector3& pos, const Vector3& dir, const Vector3& footPos, EffectManager::EffectType type = EffectManager::EffectType::BloodHit);

	//パラメータ(PlayerParam.csvから読み込む)
	PlayerParam param_;

	//最後に投げ飛ばされた距離
	float lastThrownDistance_ = 0.0f;

	//怯ませた敵
	std::weak_ptr<EnemyBase> pTarget_;

	//フィニッシュする敵
	std::weak_ptr<EnemyBase> pFinishTarget_;

	//蹴り中かどうか
	bool isKicking_ = false;

	//フィニッシュ中かどうか
	bool isFinishing_ = false;

	//パリィの成立受付中かどうか
	bool isParryAccept_ = false;

	//被弾中かどうか(被弾中は無敵)
	bool isDamaged_ = false;

	//蹴り・パリィ・フィニッシュの割り込みを止めているかどうか
	bool isActionLock_ = false;

	//レーザーサイト
	LaserSight laserSight_;

	//構えているときに狙っている点(銃の向きを合わせるのに使う)
	Vector3 aimPoint_;
	bool isAimPointValid_ = false;

	//カメラの注視点の高さ
	float cameraTargetHeight_ = 0.0f;

	//手のフレーム番号
	int handFrame_ = -1;

	//デバッグ用のレイの始点と終点
	Vector3 rayStart_ = { 0.0f,0.0f,0.0f };
	Vector3 rayEnd_ = { 0.0f,0.0f,0.0f };

	//レイキャストの結果が当たったかどうか
	bool isHitResult_ = false;

	//レイキャストの結果が敵の頭に当たったかどうか
	bool isHeadHitResult_ = false;

	//銃を表示するかどうか
	bool isDisplayPistol_ = true;

	//現在の透明度
	float currentOpacity_ = 1.0f;

	//プレイヤーカメラ
	PlayerCamera* pCamera_ = nullptr;

	//物理挙動
	Physics* physics_ = nullptr;

	//音のイベントを出す先
	NoiseBoard* pNoiseBoard_ = nullptr;

	//鳴らしている足音
	enum class Footstep
	{
		None,
		Walk,
		Run,
	};
	Footstep footstep_ = Footstep::None;
	int footstepHandle_ = -1;

	//足首のフレーム番号(プレイヤーと変装のモデル)
	int leftFootFrame_ = -1;
	int rightFootFrame_ = -1;
	int disguiseLeftFootFrame_ = -1;
	int disguiseRightFootFrame_ = -1;

	//上がっている足(1:左 -1:右 0:なし)
	int raisedFoot_ = 0;

	//床の血だまりを出すか
	bool isBloodFloorEnabled_ = true;

	//変装
	std::unique_ptr<Disguise>pDisguise_ = nullptr;

	//変装できないエリアにいて、変装を使えないかどうか
	bool isDisguiseBlocked_ = false;

	//操作を止めているかどうか
	bool isInputLock_ = false;

	//ピストル
	std::unique_ptr<Pistol>pPistol_ = nullptr;

	//ナイフ
	std::unique_ptr<Knife>pKnife_ = nullptr;

	//掴んでいる敵
	std::weak_ptr<Character>pGrabber_;

	//連打の表示に渡す情報
	MashPrompt mashPrompt_;
};

