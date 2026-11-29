#include "Model.h"
#include<Dxlib.h>
#include<cassert>
#include<filesystem>

std::unordered_map<std::wstring, Model::OriginalModel> Model::originalModels_;

Model::Model() :
	modelH_(-1)
{
}

Model::~Model()
{
	Release();
}

void Model::Load(const wchar_t* path)
{
	//念のため解放
	Release();

	//まだ読み込んでいないモデルなら、複製元として読み込む
	OriginalModel& original = originalModels_[path];
	if (original.handle == -1)
	{
		original.handle = MV1LoadModel(path);
		assert(original.handle >= 0);

		//読み込みに失敗したら表に空の情報を残さない
		if (original.handle == -1)
		{
			originalModels_.erase(path);
			return;
		}
	}

	//非同期で読み込み中なら終わるまで待つ
	if (CheckHandleASyncLoad(original.handle) == true)
	{
		WaitHandleASyncLoad(original.handle);
	}

	//元モデルを複製して使う
	modelH_ = MV1DuplicateModel(original.handle);
	assert(modelH_ >= 0);

	//複製に失敗したら、誰も使っていない元モデルは解放しておく
	if (modelH_ == -1)
	{
		if (original.refCount <= 0)
		{
			MV1DeleteModel(original.handle);
			originalModels_.erase(path);
		}
		return;
	}

	//複製に成功したときだけ使っている数を増やす
	original.refCount++;
	path_ = path;
}

void Model::Release()
{
	if (modelH_ == -1) return;

	//複製したモデルの解放
	MV1DeleteModel(modelH_);

	modelH_ = -1;//ハンドルも-1にしておく

	ReleaseOriginal(path_);
	path_.clear();
}

void Model::Preload(const std::wstring& path)
{
	//無いファイルは読まない
	if (!std::filesystem::exists(path)) return;

	OriginalModel& original = originalModels_[path];
	if (original.handle == -1)
	{
		SetUseASyncLoadFlag(true);
		original.handle = MV1LoadModel(path.c_str());
		SetUseASyncLoadFlag(false);

		if (original.handle == -1)
		{
			originalModels_.erase(path);
			return;
		}
	}
	original.refCount++;
}

void Model::ReleasePreload(const std::wstring& path)
{
	ReleaseOriginal(path);
}

bool Model::IsLoaded(const std::wstring& path)
{
	auto it = originalModels_.find(path);
	if (it == originalModels_.end()) return true;

	return CheckHandleASyncLoad(it->second.handle) != true;
}

void Model::ReleaseOriginal(const std::wstring& path)
{
	auto it = originalModels_.find(path);
	if (it == originalModels_.end()) return;

	it->second.refCount--;
	if (it->second.refCount <= 0)
	{
		MV1DeleteModel(it->second.handle);
		originalModels_.erase(it);
	}
}

void Model::Draw() const
{
	if (modelH_ != -1)
	{
		//モデルの描画
		MV1DrawModel(modelH_);
	}
}

void Model::SetMatrix(const Matrix4x4& mat)
{
	//モデルに行列を適用させる
	MV1SetMatrix(modelH_, mat.ToDxLibMatrix());
}

void Model::SetMatrix(const MATRIX& mat)
{
	//モデルに行列を適用させる
	MV1SetMatrix(modelH_, mat);
}

void Model::SetOpacity(float rate)
{
	//透明度の設定
	MV1SetOpacityRate(modelH_,rate);
}

void Model::SetBrightness(float scale)
{
	const COLOR_F color = GetColorF(scale, scale, scale, 1.0f);
	MV1SetDifColorScale(modelH_, color);
	MV1SetSpcColorScale(modelH_, color);
	MV1SetAmbColorScale(modelH_, color);
	MV1SetEmiColorScale(modelH_, color);
}

int Model::SearchFrame(const wchar_t* frameName) const
{
	return MV1SearchFrame(modelH_, frameName);
}
