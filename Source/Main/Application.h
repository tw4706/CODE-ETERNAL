#pragma once
class Application
{
	Application();
	Application(const Application& app) = delete;
	void operator=(const Application& app) = delete;

public:
	virtual~Application();

	/// <summary>
	/// インスタンスの取得
	/// </summary>
	/// <returns></returns>
	static Application& GetInstance();

	bool Init();
	void Run();
	void Terminate();

	/// <summary>
	/// アプリケーション終了要求を出す
	/// </summary>
	void SetRequestedEnd() { isRequestedEnd_ = true; }

private:
	/// <summary>
	/// F11でウィンドウとフルスクリーンを切り替える
	/// </summary>
	void UpdateScreenMode();

private:
	//ウィンドウモードかどうか
	bool isWindowMode_ = true;

	//前のフレームでF11を押していたか
	bool wasScreenKeyPressed_ = false;

	//アプリケーション終了要求があったか
	bool isRequestedEnd_ = false;
};

