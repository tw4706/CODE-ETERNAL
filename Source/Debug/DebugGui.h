#pragma once

//ImGuiに渡す日本語の文字列
#define U8(str) reinterpret_cast<const char*>(u8##str)

/// <summary>
/// デバッグ用のGUI(Dear ImGui)
/// Debugビルドでだけ動く
/// </summary>
class DebugGui
{
public:
	DebugGui() = delete;

	/// <summary>
	/// 初期化
	/// </summary>
	static void Init();

	/// <summary>
	/// フレームの開始
	/// </summary>
	static void BeginFrame();

	/// <summary>
	/// 描画
	/// </summary>
	static void EndFrame();

	/// <summary>
	/// 終了
	/// </summary>
	static void Terminate();
};
