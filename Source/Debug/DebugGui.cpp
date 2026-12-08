#include "DebugGui.h"

#ifdef _DEBUG
#include <DxLib.h>
#include <d3d11.h>
#include <filesystem>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace
{
	//日本語のフォント
	const char* const kFontPath = "C:\\Windows\\Fonts\\meiryo.ttc";
	constexpr float kFontSize = 18.0f;

	//DxLibのデバイスコンテキスト
	ID3D11DeviceContext* pContext = nullptr;

	/// <summary>
	/// メインウィンドウのメッセージをImGuiに渡す
	/// </summary>
	LRESULT CALLBACK HookWinProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		//ImGuiが使ったメッセージはDxLibに渡さない
		if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
		{
			SetUseHookWinProcReturnValue(true);
			return true;
		}
		return 0;
	}
}

void DebugGui::Init()
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	//ドッキングと別ウィンドウ化を有効にする
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

	//別ウィンドウにしたときに見た目をそろえる
	ImGui::StyleColorsDark();
	ImGuiStyle& style = ImGui::GetStyle();
	style.WindowRounding = 0.0f;
	style.Colors[ImGuiCol_WindowBg].w = 1.0f;

	//フォント
	if (std::filesystem::exists(kFontPath))
	{
		io.Fonts->AddFontFromFileTTF(kFontPath, kFontSize);
	}
	else
	{
		io.Fonts->AddFontDefault();
	}

	//DxLibのウィンドウとデバイスにつなぐ
	auto* pDevice = static_cast<ID3D11Device*>(const_cast<void*>(GetUseDirect3D11Device()));
	pContext = static_cast<ID3D11DeviceContext*>(const_cast<void*>(GetUseDirect3D11DeviceContext()));
	ImGui_ImplWin32_Init(GetMainWindowHandle());
	ImGui_ImplDX11_Init(pDevice, pContext);
	SetHookWinProc(HookWinProc);

	//別ウィンドウを触っている間もゲームを止めない
	SetAlwaysRunFlag(true);
}

void DebugGui::BeginFrame()
{
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
}

void DebugGui::EndFrame()
{
	ImGui::Render();

	//DxLibの溜まっている描画を先に出す
	RenderVertex();

	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

	//別ウィンドウの更新と描画
	if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	{
		//DxLibの描画先を覚えておく
		ID3D11RenderTargetView* pRenderTarget = nullptr;
		ID3D11DepthStencilView* pDepthStencil = nullptr;
		pContext->OMGetRenderTargets(1, &pRenderTarget, &pDepthStencil);
		UINT viewportNum = 1;
		D3D11_VIEWPORT viewport = {};
		pContext->RSGetViewports(&viewportNum, &viewport);

		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();

		//DxLibの描画先に戻す
		pContext->OMSetRenderTargets(1, &pRenderTarget, pDepthStencil);
		pContext->RSSetViewports(viewportNum, &viewport);
		if (pRenderTarget) pRenderTarget->Release();
		if (pDepthStencil) pDepthStencil->Release();
	}

	//DxLibの描画の設定を戻す
	RefreshDxLibDirect3DSetting();
}

void DebugGui::Terminate()
{
	SetHookWinProc(nullptr);
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
}

#else

void DebugGui::Init() {}
void DebugGui::BeginFrame() {}
void DebugGui::EndFrame() {}
void DebugGui::Terminate() {}

#endif
