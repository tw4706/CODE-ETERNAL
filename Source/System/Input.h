#pragma once
#include"Vector3.h"
#include<array>
#include<map>
#include<string>
#include<vector>

/// <summary>
/// 周辺機器種別
/// </summary>
enum class PeripheralType
{
	keyboard,
	pad1,
	padXInput,
	padXInputTrigger,	//XInputのトリガー(LT/RT)
};

//XInputのトリガーの種類(padXInputTriggerのidに使う)
constexpr int kXInputLeftTrigger = 0;	//LT
constexpr int kXInputRightTrigger = 1;	//RT

struct InputState
{
	PeripheralType type;	//入力された機器の種別
	int id;					//入力情報が入る(キーボードの場合はインデックス、パッドの場合はビット)
};

class Input
{
public:

	/// <summary>
	/// インスタンスの作成
	/// </summary>
	/// <returns>インスタンス</returns>
	static Input& GetInstance();

private:
	//初期化処理
	Input();

	//コピー禁止
	Input(const Input&) = delete;
	Input& operator=(const Input&) = delete;

public:
	//更新処理
	void Update();
	//ボタンが押されたか
	bool IsPressed(const char* name)const;

	//ボタンが今押されたかどうか
	bool IsTriggered(const char* name)const;

	//何かのキーかボタンを押した瞬間か
	bool IsAnyTriggered() const;

	//アナログスティックの更新
	void UpdateAnalogStick();

	//移動の入力が現在あるかどうか
	bool HasMoveInput() const;

	//カメラの向きを考慮しない入力の向きと強さのベクトルを返す
	Vector3 GetRawMoveInput() const;

	//スティック情報の取得
	Vector3 GetStickRight()const { return stickRight_; }

	//本物の入力の代わりに、決めた入力を使うかどうか(動画の録画用)
	void SetVirtualEnabled(bool isEnabled) { isVirtual_ = isEnabled; }

	//次のフレームに押すボタンと左スティック(SetVirtualEnabledがtrueのときだけ使う)
	void SetVirtualInput(const std::vector<std::string>& pressedNames, const Vector3& stickLeft);
private:
	std::map<std::string, std::vector<InputState>>inputTable_;	//イベント名と実際の入力の対応表
	std::map<std::string, bool>inputData_;						//実際に入力されたかどうかのデータ
	std::map<std::string, bool>lastInputData_;					//最後に入力されたかどうかのデータ

	Vector3 stickLeft_ = { 0.0f,0.0f,0.0f };
	Vector3 stickRight_ = { 0.0f,0.0f,0.0f };

	//XInputの取得
	XINPUT_STATE xInputState_={};

	//パッドが接続できているかどうか
	bool isXInputConnected_ =false;

	//今のフレームで何か押しているか
	bool isAnyPressed_ = false;

	//前のフレームで何か押していたか
	bool wasAnyPressed_ = false;

	//決めた入力を使うかどうか
	bool isVirtual_ = false;

	//決めた入力で押しているボタンと左スティック
	std::vector<std::string> virtualPressed_;
	Vector3 virtualStickLeft_ = { 0.0f,0.0f,0.0f };
};

