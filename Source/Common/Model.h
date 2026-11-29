#pragma once
#include"Matrix4x4.h"
#include<string>
#include<unordered_map>
class Model
{
public:
	Model();
	virtual~Model();

	//コピーするとハンドルを二重に解放してしまうため禁止
	Model(const Model&) = delete;
	Model& operator=(const Model&) = delete;

	/// <summary>
	/// モデルの読み込み
	/// 同じパスの元モデルは1回だけ読み込み、複製して使う
	/// </summary>
	/// <param name="path">モデルのパス</param>
	void Load(const wchar_t* path);

	/// <summary>
	/// モデルの解放
	/// 複製を削除し,誰にも使われなくなったら元モデルも削除
	/// </summary>
	void Release();

	/// <summary>
	/// 元モデルを非同期で読み込み始める
	/// </summary>
	/// <param name="path">モデルのパス</param>
	static void Preload(const std::wstring& path);

	/// <summary>
	/// Preloadで残していた元モデルを手放す
	/// </summary>
	/// <param name="path">モデルのパス</param>
	static void ReleasePreload(const std::wstring& path);

	/// <summary>
	/// 元モデルの読み込みが終わったか
	/// </summary>
	/// <param name="path">モデルのパス</param>
	static bool IsLoaded(const std::wstring& path);

	void Draw() const;

	/// <summary>
	/// 行列のセット
	/// </summary>
	/// <param name="mat">行列</param>
	void SetMatrix(const Matrix4x4& mat);

	/// <summary>
	/// 行列のセット(オーバーロード)
	/// </summary>
	/// <param name="mat">行列</param>
	void SetMatrix(const MATRIX& mat);

	/// <summary>
	/// モデルの透明度の設定
	/// モデルを半透明にしたいので設定してカメラに近づくにつれて半透明にしていく
	/// </summary>
	/// <param name="rate">透明度</param>
	void SetOpacity(float rate);

	/// <summary>
	/// モデルの明るさの倍率の設定
	/// </summary>
	/// <param name="scale">1で元の色、0で真っ黒</param>
	void SetBrightness(float scale);

	/// <summary>
	/// フレームサーチ
	/// </summary>
	int SearchFrame(const wchar_t*frameName)const;

	/// <summary>
	/// ハンドルの取得
	/// </summary>
	/// <returns>モデルハンドル</returns>
	int GetHandle()const { return modelH_; }

private:
	/// <summary>
	/// 複製元のモデルの情報
	/// </summary>
	struct OriginalModel
	{
		int handle = -1;	//元モデルのハンドル
		int refCount = 0;	//複製して使っている数(Preloadの分も含む)
	};

	/// <summary>
	/// 元モデルを使っている数を減らし、0になったら解放する
	/// </summary>
	static void ReleaseOriginal(const std::wstring& path);

	//パスごとの元モデルのマップ
	static std::unordered_map<std::wstring, OriginalModel> originalModels_;

	//モデルハンドル(複製)
	int modelH_;

	//読み込んだモデルのパス
	std::wstring path_;
};

