#pragma once
#include <string>

/// <summary>
/// 起動オプション「-record 名前 出力フォルダ」で、画面を1フレームずつ画像に保存する(説明カードの動画づくり用)
/// </summary>
class MovieCapture
{
public:
	/// <summary>
	/// 起動オプションを読む
	/// </summary>
	static void ParseCommandLine();

	/// <summary>
	/// 録画を頼まれて起動したかどうか
	/// </summary>
	static bool IsRequested() { return !name_.empty(); }

	/// <summary>
	/// 録画する動画の名前(disguise/parry)
	/// </summary>
	static const std::wstring& GetName() { return name_; }

	/// <summary>
	/// 保存を始める・やめる(やめたら終了する)
	/// </summary>
	static void Start() { isCapturing_ = true; }
	static void Finish() { isCapturing_ = false; isFinished_ = true; }

	/// <summary>
	/// 保存中なら今の画面を画像にする(画面に反映する前に呼ぶ)
	/// </summary>
	static void CaptureFrame();

	/// <summary>
	/// 録画が終わってゲームを閉じてよいか
	/// </summary>
	static bool IsFinished() { return isFinished_; }

private:
	static inline std::wstring name_;
	static inline std::wstring outDir_;
	static inline bool isCapturing_ = false;
	static inline bool isFinished_ = false;
	static inline int frame_ = 0;
};
