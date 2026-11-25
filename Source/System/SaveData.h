#pragma once
#include <string>

class SaveData
{
public:

	//カメラ感度の段階の範囲
	static constexpr int kMinCameraSensitivity = 1;
	static constexpr int kMaxCameraSensitivity = 10;

	//エイムアシストの強さの上限
	static constexpr int kMaxAimAssistLevel = 10;

	SaveData();
	~SaveData();

	//コピーを禁止
	SaveData(const SaveData&) = delete;
	SaveData& operator=(const SaveData&) = delete;

	/// <summary>
	/// セーブデータのロード
	/// </summary>
	/// <returns>読み込めたらtrue</returns>
	bool Load();

	/// <summary>
	/// セーブデータへのセーブ
	/// </summary>
	/// <returns>書き込めたらtrue</returns>
	bool Save();

	/// <summary>
	/// ハイスコアの更新
	/// </summary>
	/// <param name="score">今回のスコア</param>
	void UpdateHighScore(int score);

	/// <summary>
	/// ハイスコアの取得
	/// </summary>
	int GetHighScore() const { return highScore_; }

	/// <summary>
	/// カメラの水平感度取得
	/// </summary>
	/// <returns></returns>
	int GetCameraSensitivityX()const { return cameraSensitivityX_; }

	/// <summary>
	/// カメラの上下感度取得
	/// </summary>
	/// <returns></returns>
	int GetCameraSensitivityY()const { return cameraSensitivityY_; }

	/// <summary>
	/// カメラの水平感度の設定
	/// </summary>
	/// <returns></returns>
	void SetCameraSensitivityX(int sensivityX) { cameraSensitivityX_ = sensivityX; }

	/// <summary>
	/// カメラの上下感度の設定
	/// </summary>
	/// <returns></returns>
	void SetCameraSensitivityY(int sensivityY) { cameraSensitivityY_ = sensivityY; }

	/// <summary>
	/// エイムアシストの強さの取得
	/// </summary>
	int GetAimAssistLevel() const { return aimAssistLevel_; }

	/// <summary>
	/// エイムアシストの強さの設定
	/// </summary>
	/// <param name="level">強さの段階</param>
	void SetAimAssistLevel(int level) { aimAssistLevel_ = level; }

	/// <summary>
	/// 最後に遊んだステージのIdの取得(まだ遊んでいなければ空)
	/// </summary>
	const std::string& GetLastStageId() const { return lastStageId_; }

	/// <summary>
	/// 最後に遊んだステージのIdの設定
	/// </summary>
	/// <param name="id">ステージのId(StageList.csvのId)</param>
	void SetLastStageId(const std::string& id) { lastStageId_ = id; }

private:

	//ハイスコア
	int highScore_ = 0;

	//カメラの水平感度
	int cameraSensitivityX_ = 5;

	//カメラの上下感度
	int cameraSensitivityY_ = 5;

	//エイムアシストの強さ
	int aimAssistLevel_ = 5;

	//最後に遊んだステージのId
	std::string lastStageId_;
};
