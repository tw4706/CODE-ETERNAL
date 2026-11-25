#include "DebugRenderer.h"
#include "DebugGui.h"
#include "imgui.h"
#include <DxLib.h>
#include <cstdarg>
#include <cwchar>

namespace
{
	//文字の行の間隔と位置
	constexpr int kTextX = 0;
	constexpr int kTextY = 0;
	constexpr int kTextLineHeight = 20;

	//1行の文字数の上限
	constexpr int kTextBufferSize = 256;

	//ImGuiに出す種類の名前
	const char* const kCategoryNames[] =
	{
		U8("グリッド"),
		U8("ナビメッシュ"),
		U8("当たり判定"),
		U8("敵の視界"),
		U8("敵の追跡範囲"),
		U8("敵の経路"),
		U8("敵の巡回ポイント"),
		U8("プレイヤーの銃口とレイ"),
		U8("プレイヤーカメラ"),
		U8("音のイベント"),
		U8("敵の攻撃権"),
		U8("画面の文字"),
	};
	static_assert(sizeof(kCategoryNames) / sizeof(kCategoryNames[0]) == static_cast<int>(DebugCategory::Num),
		"kCategoryNamesとDebugCategoryの数をそろえてください");
}

DebugRenderer& DebugRenderer::GetInstance()
{
	static DebugRenderer instance;
	return instance;
}

DebugRenderer::DebugRenderer()
{
	for (bool& isEnabled : isEnabled_) isEnabled = true;
}

bool DebugRenderer::IsEnabled(DebugCategory category) const
{
	return isEnabled_[static_cast<int>(category)];
}

#ifdef _DEBUG

void DebugRenderer::Line(const Vector3& start, const Vector3& end, unsigned int color, DebugCategory category)
{
	if (!IsEnabled(category)) return;
	lines_.push_back({ start, end, color });
}

void DebugRenderer::Sphere(const Vector3& center, float radius, unsigned int color, bool isFill, DebugCategory category, int divNum)
{
	if (!IsEnabled(category)) return;
	spheres_.push_back({ center, radius, color, isFill, divNum });
}

void DebugRenderer::Capsule(const Vector3& start, const Vector3& end, float radius, unsigned int color, bool isFill, DebugCategory category, int divNum)
{
	if (!IsEnabled(category)) return;
	capsules_.push_back({ start, end, radius, color, isFill, divNum });
}

void DebugRenderer::Text(unsigned int color, const wchar_t* format, ...)
{
	if (!IsEnabled(DebugCategory::Text)) return;

	wchar_t buffer[kTextBufferSize];
	va_list args;
	va_start(args, format);
	vswprintf(buffer, kTextBufferSize, format, args);
	va_end(args);
	texts_.push_back({ buffer, color });
}

void DebugRenderer::Draw3D()
{
	for (const LineRequest& line : lines_)
	{
		DrawLine3D(line.start.ToDxlibVector(), line.end.ToDxlibVector(), line.color);
	}
	for (const SphereRequest& sphere : spheres_)
	{
		DrawSphere3D(sphere.center.ToDxlibVector(), sphere.radius, sphere.divNum, sphere.color, sphere.color, sphere.isFill);
	}
	for (const CapsuleRequest& capsule : capsules_)
	{
		DrawCapsule3D(capsule.start.ToDxlibVector(), capsule.end.ToDxlibVector(), capsule.radius, capsule.divNum,
			capsule.color, capsule.color, capsule.isFill);
	}

	lines_.clear();
	spheres_.clear();
	capsules_.clear();
}

void DebugRenderer::Draw2D()
{
	int y = kTextY;
	for (const TextRequest& text : texts_)
	{
		DrawString(kTextX, y, text.text.c_str(), text.color);
		y += kTextLineHeight;
	}
	texts_.clear();
}

void DebugRenderer::DrawGui()
{
	ImGui::Begin(U8("デバッグ描画"));
	for (int i = 0; i < static_cast<int>(DebugCategory::Num); i++)
	{
		ImGui::Checkbox(kCategoryNames[i], &isEnabled_[i]);
	}
	ImGui::End();
}

#else

//Releaseでは何もしない
void DebugRenderer::Line(const Vector3&, const Vector3&, unsigned int, DebugCategory) {}
void DebugRenderer::Sphere(const Vector3&, float, unsigned int, bool, DebugCategory, int) {}
void DebugRenderer::Capsule(const Vector3&, const Vector3&, float, unsigned int, bool, DebugCategory, int) {}
void DebugRenderer::Text(unsigned int, const wchar_t*, ...) {}
void DebugRenderer::Draw3D() {}
void DebugRenderer::Draw2D() {}
void DebugRenderer::DrawGui() {}

#endif
