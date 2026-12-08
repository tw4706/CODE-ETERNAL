#pragma once
#include "Vector3.h"
#include <map>
#include <vector>

class SoundManager
{
public:
	/// <summary>
	/// BGMの種類
	/// </summary>
	enum class BgmType
	{
		Title,			//タイトル
		StageSelect,	//ステージセレクト
		Game,			//ゲーム
		GameAlert,		//ゾンビに気付かれている
		ScoreAttack,	//スコアアタック
		Boss,			//ボス
		Result,			//リザルト
		GameOver,		//ゲームオーバーのジングル
		GameClear,		//ステージクリアのジングル
	};

	/// <summary>
	/// SEの種類
	/// </summary>
	enum class SeType
	{
		Decide,				//決定
		Cancel,				//キャンセル
		CursorMove,			//カーソル移動
		Shot,				//射撃
		EmptyShot,			//弾切れ
		Reload,				//リロード
		ReloadEnd,			//リロードの終わり(弾が補充された)
		Knife,				//ナイフ
		Kick,				//キック
		Parry,				//パリィ
		Disguise,			//変装
		DisguiseRelease,	//変装解除
		PlayerHit,			//プレイヤー被弾
		EnemyHit,			//敵被弾
		HeadShot,			//ヘッドショット
		WallBreak,			//壁破壊
		BossLand,			//ボス着地
		ZombieVoice,		//ゾンビのうめき声
		TextType,			//文字送り
		ResultCount,		//リザルトの数字のカウントアップ
		ResultRank,			//リザルトのランクの叩きつけ
		NewRecord,			//最高記録の更新
		TitleDecide,		//タイトルでボタンを押した
		YariCharge,			//槍ゾンビの溜め
		ZombieBite,			//ゾンビの噛みつき
		EnemyDeath,			//ザコの死亡
		BossDeathVoice,		//ボスの断末魔
		BossDeathDown,		//ボスが倒れ切った
		ZombieScream,		//ゾンビが見つけて叫ぶ
		YariThrust,			//槍ゾンビの突き
		BossScream,			//ボスの咆哮
		ItemGet,			//アイテム取得
		GameStart,			//MISSION START
		PlayerWalk,			//プレイヤーの歩く足音(ループ)
		PlayerRun,			//プレイヤーの走る足音(ループ)
		EnemyPrevAttack,	//敵の攻撃の予兆
		BossDown,			//ボスのダウン
		PlayerFallGround,	//投げられて地面に当たる
		FinishStrike,		//フィニッシュの連続斬り
		FinishAttack,		//フィニッシュの最後の一撃
		TimeAlert,			//残り時間の警告
		StageStart,			//作戦開始
		ZombieWalk,			//変装中の足音
		PlayerRunStep,		//走りの1歩
	};

	/// <summary>
	/// プレイヤーの声の種類
	/// </summary>
	enum class VoiceType
	{
		Knife,			//ナイフ
		Kick,			//キック
		Parry,			//パリィ成功
		Damage,			//被弾
		Finish,			//フィニッシュの一撃
	};

	/// <summary>
	/// インスタンスの取得
	/// </summary>
	static SoundManager& GetInstance();

	/// <summary>
	/// すべての音の読み込み
	/// </summary>
	void LoadAll();

	/// <summary>
	/// BGMのフェードと音量の更新
	/// </summary>
	void Update();

	/// <summary>
	/// BGMの再生
	/// </summary>
	void PlayBgm(BgmType type);

	/// <summary>
	/// 2曲を同時にループで流す。SetBgmSubActiveで音量を入れ替える
	/// </summary>
	/// <param name="type">ふだん聞こえる曲</param>
	/// <param name="subType">入れ替えて聞かせる曲</param>
	void PlayBgm(BgmType type, BgmType subType);

	/// <summary>
	/// 2曲のうち、入れ替えた曲を聞かせるかどうか
	/// </summary>
	void SetBgmSubActive(bool isActive) { isSubBgmActive_ = isActive; }

	/// <summary>
	/// BGMを止めてジングルを1回だけ鳴らす
	/// </summary>
	void PlayJingle(BgmType type);

	/// <summary>
	/// BGMの停止
	/// </summary>
	void StopBgm();

	/// <summary>
	/// SEの再生
	/// </summary>
	void PlaySe(SeType type);

	/// <summary>
	/// SEをループで再生し、ハンドルを返す
	/// </summary>
	/// <param name="type">SEの種類</param>
	/// <returns>止めるときに使うハンドル。鳴らせなければ-1</returns>
	int PlaySeLoop(SeType type);

	/// <summary>
	/// プレイヤーの声の再生
	/// </summary>
	void PlayVoice(VoiceType type);

	/// <summary>
	/// 種類を指定したSEの停止
	/// </summary>
	void StopSe(SeType type);

	/// <summary>
	/// 鳴らしたハンドルを指定したSEの停止
	/// </summary>
	/// <param name="handle">PlaySe3Dが返したハンドル</param>
	void StopSeHandle(int handle);

	/// <summary>
	/// すべてのSEの停止
	/// </summary>
	void StopAllSe();

	/// <summary>
	/// 再生中の音をすべて一時停止
	/// </summary>
	void PauseAll();

	/// <summary>
	/// 一時停止した音を続きから再生
	/// </summary>
	void ResumeAll();

	/// <summary>
	/// BGMの音量の設定
	/// </summary>
	/// <param name="rate">0.0から1.0</param>
	void SetBgmVolume(float rate);

	/// <summary>
	/// SEの音量の設定
	/// </summary>
	/// <param name="rate">0.0から1.0</param>
	void SetSeVolume(float rate);

	/// <summary>
	/// SEの音量の割合の取得
	/// </summary>
	float GetSeVolumeRate() const { return seVolumeRate_; }

	/// <summary>
	/// すべての音の削除
	/// </summary>
	void Release();

	/// <summary>
	/// 位置つきで鳴らし、ハンドルを返す
	/// </summary>
	/// <param name="type"></param>
	/// <param name="pos"></param>
	/// <returns></returns>
	int PlaySe3D(SeType type, const Vector3& pos);

	/// <summary>
	/// 聞く位置と右向きの設定
	/// </summary>
	/// <param name="pos"></param>
	/// <param name="right"></param>
	void SetListener(const Vector3& pos, const Vector3& right);

	/// <summary>
	/// 鳴っている3Dの音(デバッグ表示用)
	/// </summary>
	struct Se3DDebugInfo
	{
		SeType type = SeType::Decide;
		Vector3 pos;
		float minDistance = 0.0f;
		float maxDistance = 0.0f;
		int volume = 0;		//0から255
		int pan = 0;		//-10000から10000
	};

	/// <summary>
	/// 鳴っている3Dの音の一覧の取得(デバッグ表示用)
	/// </summary>
	std::vector<Se3DDebugInfo> GetSe3DDebugInfos() const;

	/// <summary>
	/// 聞く位置の取得
	/// </summary>
	const Vector3& GetListenerPos() const { return listenerPos_; }

	/// <summary>
	/// 聞く右向きの取得
	/// </summary>
	const Vector3& GetListenerRight() const { return listenerRight_; }

private:
	SoundManager() = default;

	//コピー禁止
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;

	/// <summary>
	/// BGMのフェードの状態
	/// </summary>
	enum class FadeState
	{
		None,
		FadeIn,
		FadeOut,
	};

	/// <summary>
	/// 読み込んだBGM
	/// </summary>
	struct Bgm
	{
		int handle = -1;
		int volume = 0;
	};

	/// <summary>
	/// 読み込んだSE
	/// </summary>
	struct Se
	{
		std::vector<int> handles;
		int volume = 0;
		float minDistance = 0.0f;
		float maxDistance = 0.0f;
	};

	/// <summary>
	/// 読み込んだ声
	/// </summary>
	struct Voice
	{
		std::vector<int> handles;
		int volume = 0;
		int intervalMs = 0;
		bool isInterrupt = false;
		size_t nextIndex = 0;
		int lastPlayTime = 0;
		bool hasPlayed = false;
	};

	struct PlayingSe3D
	{
		int handle=-1;//ハンドル
		Vector3 pos;//位置
		SeType type;//SEの種類
	};

	/// <summary>
	/// 声の読み込み
	/// </summary>
	void LoadVoices();

	/// <summary>
	/// BGMを頼む。同じ組み合わせなら続け、違えばフェードアウトしてから切り替える
	/// </summary>
	void RequestBgm(BgmType type, bool hasSub, BgmType subType);

	/// <summary>
	/// BGMの再生を始める
	/// </summary>
	void StartBgm(BgmType type, bool hasSub, BgmType subType);

	/// <summary>
	/// 鳴っているBGMの音を止める
	/// </summary>
	void StopBgmSound();

	/// <summary>
	/// 再生中のBGMに音量を反映
	/// </summary>
	void ApplyBgmVolume();

	//種類ごとの読み込んだ音
	std::map<BgmType, Bgm> bgms_;
	std::map<SeType, Se> ses_;
	std::map<VoiceType, Voice> voices_;

	//鳴っている声
	int currentVoiceHandle_ = -1;

	//再生中のBGM
	BgmType currentBgm_ = BgmType::Title;
	bool isBgmPlaying_ = false;

	//鳴らしているジングル
	int jingleHandle_ = -1;

	//同時に流している2曲目
	BgmType subBgm_ = BgmType::Title;
	bool hasSubBgm_ = false;

	//2曲目を聞かせるかどうかと、今の2曲目の割合(0から1)
	bool isSubBgmActive_ = false;
	float subBgmRate_ = 0.0f;

	//フェードアウトのあとに再生するBGM
	BgmType nextBgm_ = BgmType::Title;
	bool hasNextBgm_ = false;
	BgmType nextSubBgm_ = BgmType::Title;
	bool nextHasSubBgm_ = false;

	//BGMのフェード
	FadeState fadeState_ = FadeState::None;
	float fadeRate_ = 1.0f;

	//BGMとSEの音量の割合
	float bgmVolumeRate_ = 1.0f;
	float seVolumeRate_ = 1.0f;

	//一時停止中かどうか
	bool isPaused_ = false;

	//聞く位置
	Vector3 listenerPos_ = {0.0f,0.0f,0.0f};

	//右向き
	Vector3 listenerRight_ = {1.0f,0.0f,0.0f};

	//一時停止したSEのハンドル
	std::vector<int> pausedSeHandles_;

	//鳴っている3Dの音
	std::vector<PlayingSe3D>playingSe3Ds_;
};
