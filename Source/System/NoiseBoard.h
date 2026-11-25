#pragma once
#include"Vector3.h"
#include<vector>

/// <summary>
/// 敵に聞こえる音のイベントを1フレーム分ためる
/// </summary>
class NoiseBoard
{
public:
	/// <summary>
	/// 音の種類
	/// </summary>
	enum class NoiseType
	{
		Footstep,	//足音
		Action,		//行動の音
		Gunshot		//銃声
	};

	/// <summary>
	/// 音のイベント
	/// </summary>
	struct Noise
	{
		Vector3 pos;						//音の位置
		float radius = 0.0f;				//音の届く距離
		NoiseType type = NoiseType::Action;	//音の種類
	};

	/// <summary>
	/// 音を出す
	/// </summary>
	void Emit(const Noise& noise);

	/// <summary>
	/// 今フレームに出た音の一覧の取得
	/// </summary>
	const std::vector<Noise>& GetNoises() const;

	/// <summary>
	/// 音の一覧を空にする(全員が聞いたあと、フレームの最後に呼ぶ)
	/// </summary>
	void Clear();

private:
	//今フレームに出た音
	std::vector<Noise> noises_;
};
