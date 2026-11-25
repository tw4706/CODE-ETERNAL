#pragma once

class DebugCamera;
class PlayerCamera;

/// <summary>
/// デバッグカメラの切り替え(F1でON/OFF、F2でカメラを動かす/置いたままプレイする)
/// </summary>
class DebugCameraSwitch
{
public:
	//デバッグカメラの状態
	enum class Mode
	{
		None,	//使わない
		Free,	//カメラを動かす
		Play,	//カメラはその場に置いたまま、プレイヤーを操作する
	};

	/// <summary>
	/// 入力に合わせてモードを切り替える
	/// </summary>
	/// <param name="debugCamera">切り替えるときに位置を合わせる</param>
	/// <param name="playerCamera">ONにしたときに位置と向きを写す元</param>
	void Update(DebugCamera& debugCamera, const PlayerCamera& playerCamera);

	/// <summary>
	/// モードに合わせてカメラを更新する
	/// </summary>
	void UpdateCamera(DebugCamera& debugCamera, PlayerCamera& playerCamera) const;

	/// <summary>
	/// 今のモード
	/// </summary>
	Mode GetMode() const { return mode_; }

	/// <summary>
	/// このフレームでプレイヤーを止める必要があるか(カメラを動かすモードに切り替えた瞬間)
	/// </summary>
	bool IsStopPlayerRequested() const { return isStopPlayerRequested_; }

private:
	//今のモード
	Mode mode_ = Mode::None;

	//このフレームでプレイヤーを止める必要があるか
	bool isStopPlayerRequested_ = false;
};
