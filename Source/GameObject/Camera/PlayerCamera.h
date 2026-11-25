#pragma once
#include "CameraBase.h"
#include "CameraEventParam.h"
#include<memory>
#include<string>
#include<vector>

class Player;
class PlayerCamera :public CameraBase
{
    //調整画面から設定を書き換える
    friend class CameraEventEditor;

public:

    PlayerCamera();
    virtual ~PlayerCamera();

    virtual void Init() override;
    virtual void Update()override;

    /// <summary>
    /// 演出イベントのカメラの設定を渡す
    /// </summary>
    /// <param name="params">場面名をキーにした設定</param>
    void SetEventParams(const std::unordered_map<std::string, CameraEventParam>& params);

    /// <summary>
    /// カメラの回転
    /// </summary>
    /// <param name="yaw">ヨー角</param>
    /// <param name="pitch">ピッチ角</param>
    void AddRotation(float yaw, float pitch)override;

    /// <summary>
    /// 回転のセット
    /// </summary>
    /// <param name="yaw">ヨー角</param>
    /// <param name="pitch"ピッチ角></param>
    void SetRotation(float yaw, float pitch);

    /// <summary>
    /// プレイヤーの設定
    /// </summary>
    /// <param name="player">プレイヤーのポインタ</param>
    void SetPlayer(std::shared_ptr<Player> player) { pPlayer_ = player; }

    /// <summary>
    /// 壁判定に使うステージのモデルハンドルの設定
    /// </summary>
    /// <param name="stageModelHandle">ステージのモデルハンドル</param>
    void SetStageModelHandle(int stageModelHandle) { stageModelHandle_ = stageModelHandle; }

    /// <summary>
    /// カメラ感度の設定
    /// </summary>
    /// <param name="yawRate">ヨー角の倍率</param>
    /// <param name="pitchRate">ピッチ角の倍率</param>
    void SetSensivirity(float yawRate, float pitchRate);

    /// <summary>
    /// エイムアシストの設定
    /// </summary>
    /// <param name="rate">回転速度の倍率</param>
    /// <param name="yawAdd">吸い付きで回すヨー角</param>
    /// <param name="pitchAdd">吸い付きで回すピッチ角</param>
    void SetAimAssist(float rate, float yawAdd, float pitchAdd);

    /// <summary>
    /// リコイルを増やす
    /// </summary>
    /// <param name="recoilPitch">反動の角度</param>
    void AddRecoil(float recoilPitch);

    /// <summary>
    /// 噛みつき演出イベントの開始
    /// </summary>
    /// <param name="enemyPos">敵の座標</param>
    /// <param name="duration">演出の長さ</param>
    void StartBiteEvent(const Vector3& enemyPos,float duration);

    /// <summary>
    /// ボス登場演出イベントの開始
    /// </summary>
    /// <param name="landPos">ボスの着地点</param>
    /// <param name="duration">演出の長さ</param>
    void StartBossIntroEvent(const Vector3& landPos,float duration);

    /// <summary>
    /// 演出イベント中に見る敵の座標を差し替える(動く敵を追うとき)
    /// </summary>
    /// <param name="enemyPos">敵の座標</param>
    void SetEventTarget(const Vector3& enemyPos) { event_.enemyPos = enemyPos; }

    /// <summary>
    /// ボス登場の飛び降りを映すイベントの開始(着地点の先にカメラを置き、向きだけボスを追う)
    /// </summary>
    /// <param name="bossPos">跳ぶ前のボスの座標</param>
    /// <param name="landPos">ボスの着地点</param>
    /// <param name="duration">演出の長さ</param>
    void StartBossJumpEvent(const Vector3& bossPos, const Vector3& landPos, float duration);

    /// <summary>
    /// フィニッシュ演出イベントの開始
    /// </summary>
    /// <param name="neckPos">敵の首の座標</param>
    /// <param name="duration">演出の長さ</param>
    void StartFinishEvent(const Vector3& neckPos, float duration);

    /// <summary>
    /// フィニッシュが当たった瞬間の演出
    /// </summary>
    /// <param name="duration">当たってから終わるまでの長さ</param>
    void OnFinishHit(float duration);

    /// <summary>
    /// 撃破演出イベントの開始
    /// </summary>
    /// <param name="enemyPos">敵の座標</param>
    /// <param name="duration">演出の長さ</param>
    void StartDefeatEvent(const Vector3& enemyPos, float duration);

    /// <summary>
    /// ボスに掴まれたときの見上げる演出イベントの開始
    /// </summary>
    /// <param name="neckPos">ボスの首の座標</param>
    /// <param name="duration">押し込み切るまでの長さ</param>
    void StartBossGrabEvent(const Vector3& neckPos, float duration);

    /// <summary>
    /// ダウン中の敵を連続で斬るときの固定カメラの開始
    /// </summary>
    /// <param name="neckPos">敵の首の座標</param>
    /// <param name="duration">押し込み切るまでの長さ</param>
    void StartDownComboEvent(const Vector3& neckPos, float duration);

    /// <summary>
    /// 演出イベントの終了
    /// </summary>
    void EndEvent();

    /// <summary>
    /// 演出イベントの更新
    /// </summary>
    void UpdateEvent();

    /// <summary>
    /// 演出イベントがアクティブかどうか
    /// </summary>
    /// <returns></returns>
    bool IsEventActive()const { return event_.isActive; }

    /// <summary>
    /// カメラを戻している途中か
    /// </summary>
    /// <returns></returns>
    bool IsReturning() const { return isReturning_; }

    /// <summary>
    /// 指定したカメラから通常カメラへ寄せる導入の開始
    /// </summary>
    /// <param name="pos">始めのカメラの位置</param>
    /// <param name="target">始めのカメラの注視点</param>
    /// <param name="time">寄せる時間</param>
    void StartOpening(const Vector3& pos, const Vector3& target, float time);

    /// <summary>
    /// パリィのズームを開始する
    /// </summary>
    void StartParryZoom();

    /// <summary>
    /// 一定時間だけ画角を指定する
    /// </summary>
    /// <param name="fov">画角</param>
    /// <param name="time">時間</param>
    void StartTimedZoom(float fov, float time);

    /// <summary>
    /// 指定した画角を解除する
    /// </summary>
    void ClearTimedZoom();

private:
    /// <summary>
    /// 開始地点からアームの方向へ伸ばしたとき、ステージに当たらない一番長い長さを求める
    /// </summary>
    /// <param name="start">開始地点</param>
    /// <param name="dir">アームの向き/param>
    /// <param name="length">アームの長さ</param>
    /// <returns>当たらない長さ</returns>
    float FindSafeArmLength(const Vector3& start, const Vector3& dir, float length);

    /// <summary>
    /// 長さを目標の長さまで伸ばす更新処理
    /// </summary>
    /// <param name="current">現在の長さ</param>
    /// <param name="target">目標の長さ</param>
    /// <returns></returns>
    float UpdateLength(float current, float target);

    /// <summary>
    /// イベントの中点・前方向・横方向を求める
    /// </summary>
    /// <returns>求められたかどうか</returns>
    bool CalcEventDir(Vector3& base, Vector3& target, Vector3& forward, Vector3& side) const;

    /// <summary>
    /// 中点からカメラへのオフセットを求める
    /// </summary>
    Vector3 CalcEventOffset(const Vector3& forward, const Vector3& side, float sideSign) const;

    /// <summary>
    /// 演出イベントの開始
    /// </summary>
    /// <param name="type">場面名</param>
    /// <param name="enemyPos">敵の座標</param>
    /// <param name="duration">演出の長さ</param>
    void StartEvent(const std::string& type, const Vector3& enemyPos, float duration);

    /// <summary>
    /// 場面のカメラの設定を取得する
    /// </summary>
    /// <param name="type">場面名</param>
    /// <returns>カメラの設定</returns>
    const CameraEventParam& GetEventParam(const std::string& type) const;

    /// <summary>
    /// 指定された画角があればそれを返す
    /// </summary>
    /// <param name="baseFov">指定がないときの画角</param>
    /// <returns>使う画角</returns>
    float UpdateTimedZoom(float baseFov);

    /// <summary>
    /// 通常カメラの設定を初期値に戻す
    /// </summary>
    void ResetNormalParam();
private:

    /// <summary>
    /// 演出イベント用構造体
    /// </summary>
    struct CameraEvent
    {
        //場面名
        std::string type;

        //カメラの設定
        CameraEventParam param;

        //イベントがアクティブかどうか
        bool isActive = false;

        //揺らしているかどうか
        bool isShaking = false;

        //イベントタイマー
        float timer = 0.0f;

        //揺れの間隔を数えるタイマー
        float shakeTimer = 0.0f;

        //揺れの間隔
        float duration = 1.0f;

        //敵の座標
        Vector3 enemyPos = { 0.0f,0.0f,0.0f };

        //イベント開始時のカメラの座標
        Vector3 startPos = { 0.0f,0.0f,0.0f };

        //イベント開始時のカメラの注視点
        Vector3 startTarget = { 0.0f,0.0f,0.0f };

        //イベント中の前方向
		Vector3 fixedForward = { 0.0f,0.0f,0.0f };

        //登場演出の着地点(IntroJumpのカメラの基準)
        Vector3 landPos = { 0.0f,0.0f,0.0f };

        //登場演出でボスが跳ぶ水平な向き(屋上から着地点へ)
        Vector3 jumpForward = { 0.0f,0.0f,1.0f };

        //カメラを置く側(1:右 -1:左)
        float sideSign = 1.0f;
    };

    /// <summary>
    /// 通常カメラの設定
    /// </summary>
    struct NormalCameraParam
    {
        Vector3 targetToCamera;     //注視点からカメラへのオフセット
        float shoulderOffset;       //肩越しの横のずらし
        float normalFov;            //通常の視野角(ラジアン)
        float aimFov;               //エイム時の視野角(ラジアン)
    };

    //通常カメラの設定
    NormalCameraParam normalParam_;

    //場面ごとのカメラの設定
    std::unordered_map<std::string, CameraEventParam> eventParams_;

    //試した演出を終える残り時間
    float debugEndTimer_ = 0.0f;

    //現在のアームの長さ
    float currentArmLength_ = 0.0f;

    //現在の肩までの距離の長さ
    float currentShoulderLength_ = 0.0f;

    //反動の角度
    float recoilPitch_ = 0.0f;

    //現在のカメラターゲット
    Vector3 currentCameraTarget_ = {0.0f,0.0f,0.0f};

    //通常カメラへ戻している最中かどうか
    bool isReturning_ = false;

    //戻し始めてからの経過時間
    float returnTimer_ = 0.0f;
    //通常カメラへ戻す時間
    float returnTime_ = 0.0f;
    //タイトルからの導入で戻しているか
    bool isOpening_ = false;

    //ヨー角とピッチ角の倍率
    float yawRate_ = 0.0f;
    float pitchRate_ = 0.0f;

    //エイムアシストの倍率と回す量
    float assistRate_ = 1.0f;
    float assistYaw_ = 0.0f;
    float assistPitch_ = 0.0f;

    //戻し始めたときのカメラの座標
    Vector3 returnStartPos_ = { 0.0f,0.0f,0.0f };

    //戻し始めたときのカメラの注視点
    Vector3 returnStartTarget_ = { 0.0f,0.0f,0.0f };

    //プレイヤー
    std::shared_ptr<Player> pPlayer_;

    //演出イベント
    CameraEvent event_;

    //指定した画角
    float zoomFov_ = 0.0f;

    //画角を指定する残り時間
    float zoomTimer_ = 0.0f;

    //壁判定に使うステージのモデルハンドル
    int stageModelHandle_ = -1;
};

