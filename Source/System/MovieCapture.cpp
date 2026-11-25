#include "MovieCapture.h"
#include "Game.h"
#include <DxLib.h>
#include <shellapi.h>
#include <cstdio>

#pragma comment(lib, "Shell32.lib")

void MovieCapture::ParseCommandLine()
{
	int argc = 0;
	LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	if (!argv) return;

	for (int i = 1; i + 2 < argc; ++i)
	{
		if (std::wstring(argv[i]) != L"-record") continue;
		name_ = argv[i + 1];
		outDir_ = argv[i + 2];
		break;
	}
	LocalFree(argv);
}

void MovieCapture::CaptureFrame()
{
	if (!isCapturing_) return;

	wchar_t path[MAX_PATH];
	swprintf_s(path, L"%s\\%05d.png", outDir_.c_str(), frame_);
	SaveDrawScreenToPNG(0, 0, Game::kScreenWidth, Game::kScreenHeight, path, 1);
	frame_++;
}
