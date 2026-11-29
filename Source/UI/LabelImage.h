#pragma once
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include <vector>

/// <summary>
/// 文字の画像(見出し・ラベル)を、表示する高さぴったりに縮めて読み込む
/// 透明な余白を切り落とし、面積平均で縮めるので、等倍で描けばガビガビにならない
/// </summary>
namespace LabelImage
{
	//これより濃い画素を文字の範囲とみなす
	constexpr int kAlphaThreshold = 8;

	//切り落としたあとに残す余白(縁取りの外側のぼかしを切らないため)
	constexpr int kTrimMargin = 2;

	/// <summary>
	/// 余白を切り落とし、指定した高さに縮めた画像を作る
	/// </summary>
	/// <param name="path">画像のパス</param>
	/// <param name="height">表示する高さ(ピクセル)</param>
	/// <returns>グラフィックハンドル(読み込めなければ-1)</returns>
	inline int Load(const wchar_t* path, int height)
	{
		const int src = LoadSoftImage(path);
		if (src == -1) return -1;

		int srcW = 0;
		int srcH = 0;
		GetSoftImageSize(src, &srcW, &srcH);

		//色を先に全部読み出しておく(色は濃さを掛けた値で持つと、縮めたときに縁が黒ずまない)
		std::vector<float> pixels(static_cast<size_t>(srcW) * srcH * 4);
		int minX = srcW;
		int minY = srcH;
		int maxX = -1;
		int maxY = -1;
		for (int y = 0; y < srcH; ++y)
		{
			for (int x = 0; x < srcW; ++x)
			{
				int r = 0, g = 0, b = 0, a = 0;
				GetPixelSoftImage(src, x, y, &r, &g, &b, &a);
				float* p = &pixels[(static_cast<size_t>(y) * srcW + x) * 4];
				p[0] = static_cast<float>(r * a);
				p[1] = static_cast<float>(g * a);
				p[2] = static_cast<float>(b * a);
				p[3] = static_cast<float>(a);
				if (a > kAlphaThreshold)
				{
					minX = (std::min)(minX, x);
					minY = (std::min)(minY, y);
					maxX = (std::max)(maxX, x);
					maxY = (std::max)(maxY, y);
				}
			}
		}
		DeleteSoftImage(src);

		//中身が無ければ画像全体を使う
		if (maxX < 0)
		{
			minX = 0;
			minY = 0;
			maxX = srcW - 1;
			maxY = srcH - 1;
		}
		minX = (std::max)(minX - kTrimMargin, 0);
		minY = (std::max)(minY - kTrimMargin, 0);
		maxX = (std::min)(maxX + kTrimMargin, srcW - 1);
		maxY = (std::min)(maxY + kTrimMargin, srcH - 1);
		const int trimW = maxX - minX + 1;
		const int trimH = maxY - minY + 1;

		//縦横比を保って、高さをそろえる
		const int dstH = (std::max)(height, 1);
		const float scale = static_cast<float>(trimH) / dstH;
		const int dstW = (std::max)(static_cast<int>(std::lround(trimW / scale)), 1);

		const int dst = MakeARGB8ColorSoftImage(dstW, dstH);
		if (dst == -1) return -1;

		//縮めた先の1画素に入る元の範囲を、重なった面積の割合で平均する
		for (int dy = 0; dy < dstH; ++dy)
		{
			const float sy0 = minY + dy * scale;
			const float sy1 = sy0 + scale;
			for (int dx = 0; dx < dstW; ++dx)
			{
				const float sx0 = minX + dx * scale;
				const float sx1 = sx0 + scale;
				float sum[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				float area = 0.0f;
				for (int sy = static_cast<int>(sy0); sy < static_cast<int>(std::ceil(sy1)) && sy < srcH; ++sy)
				{
					const float wy = (std::min)(sy1, sy + 1.0f) - (std::max)(sy0, static_cast<float>(sy));
					if (wy <= 0.0f) continue;
					for (int sx = static_cast<int>(sx0); sx < static_cast<int>(std::ceil(sx1)) && sx < srcW; ++sx)
					{
						const float wx = (std::min)(sx1, sx + 1.0f) - (std::max)(sx0, static_cast<float>(sx));
						if (wx <= 0.0f) continue;
						const float w = wx * wy;
						const float* p = &pixels[(static_cast<size_t>(sy) * srcW + sx) * 4];
						for (int c = 0; c < 4; ++c) sum[c] += p[c] * w;
						area += w;
					}
				}

				int r = 0, g = 0, b = 0, a = 0;
				if (area > 0.0f && sum[3] > 0.0f)
				{
					//濃さを掛けてあった色を元に戻す
					r = std::clamp(static_cast<int>(sum[0] / sum[3] + 0.5f), 0, 255);
					g = std::clamp(static_cast<int>(sum[1] / sum[3] + 0.5f), 0, 255);
					b = std::clamp(static_cast<int>(sum[2] / sum[3] + 0.5f), 0, 255);
					a = std::clamp(static_cast<int>(sum[3] / area + 0.5f), 0, 255);
				}
				DrawPixelSoftImage(dst, dx, dy, r, g, b, a);
			}
		}

		const int handle = CreateGraphFromSoftImage(dst);
		DeleteSoftImage(dst);
		return handle;
	}

	/// <summary>
	/// 画像の大きさの取得(読み込めていなければ0)
	/// </summary>
	inline void GetSize(int handle, int* width, int* height)
	{
		*width = 0;
		*height = 0;
		if (handle != -1) GetGraphSize(handle, width, height);
	}
}
