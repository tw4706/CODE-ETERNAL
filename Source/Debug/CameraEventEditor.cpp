#include "CameraEventEditor.h"
#include "Camera/PlayerCamera.h"
#include "Camera/CameraEventParam.h"
#include "Angle.h"
#include "imgui.h"
#include "DebugGui.h"
#include <DxLib.h>
#include <algorithm>

namespace
{
	//ラジアンから度へ
	constexpr float kRadToDeg = 180.0f / DX_PI_F;

	//演出中の文字の色
	const ImVec4 kActiveColor = ImVec4(1.0f, 0.8f, 0.2f, 1.0f);

	//値の入力欄の幅
	constexpr float kItemWidth = 160.0f;
}

CameraEventEditor::CameraEventEditor()
{
}

CameraEventEditor::~CameraEventEditor()
{
}

void CameraEventEditor::Draw(PlayerCamera& camera, const Vector3& enemyPos, const Vector3& neckPos, bool hasTarget, const std::wstring& csvPath)
{
	CollectEventTypes(camera);
	SelectPlayingType(camera);

	DrawState(camera);

	//通常カメラ
	ImGui::SeparatorText(U8("通常カメラ"));
	DrawNormalCamera(camera);

	//演出カメラ
	ImGui::SeparatorText(U8("演出カメラ"));
	if (eventTypes_.empty())
	{
		ImGui::Text(U8("CSVが読み込まれていません"));
		return;
	}

	DrawTypeSelect(camera);

	const std::string& type = eventTypes_[typeIndex_];
	CameraEventParam& param = camera.eventParams_[type];
	const bool isPlayingType = camera.event_.isActive && camera.event_.type == type;

	//演出中の場面ならすぐ反映する
	if (DrawEventParam(param) && isPlayingType)
	{
		camera.event_.param = param;
		if (param.fixedSide != 0.0f) camera.event_.sideSign = param.fixedSide;
	}
	if (isPlayingType)
	{
		ImGui::TextColored(kActiveColor, U8("演出中の場面なので、動かした値がすぐ反映される"));
	}

	//試す
	ImGui::SeparatorText(U8("試す"));
	DrawTest(camera, type, enemyPos, neckPos, hasTarget);

	//保存と読み直し
	ImGui::SeparatorText(U8("CSV"));
	DrawCsv(camera, csvPath);
}

void CameraEventEditor::DrawState(const PlayerCamera& camera) const
{
	if (camera.event_.isActive)
	{
		ImGui::TextColored(kActiveColor, U8("演出中: %s  %.2f / %.2f秒"), camera.event_.type.c_str(), camera.event_.timer, camera.event_.duration);
	}
	else
	{
		ImGui::Text(camera.isReturning_ ? U8("通常カメラへ戻し中") : U8("通常カメラ"));
	}
	ImGui::Text(U8("位置 (%.0f, %.0f, %.0f)  視野角 %.1f度"), camera.pos_.x, camera.pos_.y, camera.pos_.z, camera.fov_ * kRadToDeg);
	ImGui::Text(U8("注視点 (%.0f, %.0f, %.0f)"), camera.cameraTarget_.x, camera.cameraTarget_.y, camera.cameraTarget_.z);
}

void CameraEventEditor::DrawNormalCamera(PlayerCamera& camera)
{
	auto& normalParam = camera.normalParam_;

	ImGui::DragFloat3(U8("注視点からの位置"), &normalParam.targetToCamera.x, 1.0f);
	ImGui::DragFloat(U8("肩のずらし"), &normalParam.shoulderOffset, 1.0f);
	float normalFovDeg = normalParam.normalFov * kRadToDeg;
	if (ImGui::SliderFloat(U8("視野角"), &normalFovDeg, 10.0f, 120.0f, "%.1f"))
	{
		normalParam.normalFov = DegToRad(normalFovDeg);
	}
	float aimFovDeg = normalParam.aimFov * kRadToDeg;
	if (ImGui::SliderFloat(U8("エイム時の視野角"), &aimFovDeg, 10.0f, 120.0f, "%.1f"))
	{
		normalParam.aimFov = DegToRad(aimFovDeg);
	}
	if (ImGui::Button(U8("初期値に戻す")))
	{
		camera.ResetNormalParam();
	}
	ImGui::TextDisabled(U8("※通常カメラはCSVがないので、決めた値はコードの定数に書き写す"));
}

void CameraEventEditor::DrawTypeSelect(const PlayerCamera& camera)
{
	typeIndex_ = std::clamp(typeIndex_, 0, static_cast<int>(eventTypes_.size()) - 1);
	if (ImGui::BeginCombo(U8("場面"), eventTypes_[typeIndex_].c_str()))
	{
		for (int i = 0; i < static_cast<int>(eventTypes_.size()); ++i)
		{
			if (ImGui::Selectable(eventTypes_[i].c_str(), i == typeIndex_))
			{
				typeIndex_ = i;
			}
		}
		ImGui::EndCombo();
	}

	//演出中の場面を選ぶ
	if (camera.event_.isActive && !camera.event_.type.empty())
	{
		ImGui::SameLine();
		if (ImGui::SmallButton(U8("演出中の場面")))
		{
			const int index = FindTypeIndex(camera.event_.type);
			if (index != -1) typeIndex_ = index;
		}
	}
}

bool CameraEventEditor::DrawEventParam(CameraEventParam& param)
{
	bool isChanged = false;
	ImGui::PushItemWidth(kItemWidth);
	isChanged |= ImGui::DragFloat(U8("横の距離"), &param.sideDistance, 1.0f);
	isChanged |= ImGui::DragFloat(U8("後ろの距離"), &param.backDistance, 1.0f);
	isChanged |= ImGui::DragFloat(U8("高さ"), &param.height, 1.0f);
	isChanged |= ImGui::DragFloat(U8("注視点の高さ"), &param.targetHeight, 1.0f);
	isChanged |= ImGui::SliderFloat(U8("注視点の敵寄り"), &param.targetRate, 0.0f, 1.0f, "%.2f");
	isChanged |= ImGui::DragFloat(U8("寄せる時間"), &param.blendTime, 0.01f, 0.0f, 10.0f, "%.2f");
	isChanged |= ImGui::DragFloat(U8("戻す時間"), &param.returnTime, 0.01f, 0.0f, 10.0f, "%.2f");
	isChanged |= ImGui::SliderFloat(U8("押し込みの割合"), &param.pushInRate, 0.1f, 2.0f, "%.2f");
	float pushInFovDeg = param.pushInFov * kRadToDeg;
	if (ImGui::SliderFloat(U8("押し込みの視野角"), &pushInFovDeg, 10.0f, 120.0f, "%.1f"))
	{
		param.pushInFov = DegToRad(pushInFovDeg);
		isChanged = true;
	}
	isChanged |= ImGui::DragFloat(U8("寄せ始めのフレーム"), &param.syncStartFrame, 0.5f, 0.0f, 300.0f, "%.1f");
	isChanged |= ImGui::DragFloat(U8("寄せ終わりのフレーム"), &param.syncEndFrame, 0.5f, 0.0f, 300.0f, "%.1f");

	if (ImGui::TreeNodeEx(U8("揺れ"), ImGuiTreeNodeFlags_DefaultOpen))
	{
		isChanged |= ImGui::DragFloat(U8("開始時の揺れの時間"), &param.startShakeTime, 0.01f, 0.0f, 5.0f, "%.2f");
		isChanged |= ImGui::DragFloat(U8("開始時の揺れの強さ"), &param.startShakePower, 0.1f, 0.0f, 50.0f, "%.1f");
		isChanged |= ImGui::Checkbox(U8("寄せ終わったら揺らし続ける"), &param.isShakeOnStart);
		isChanged |= ImGui::DragFloat(U8("揺れの間隔"), &param.shakeInterval, 0.01f, 0.0f, 5.0f, "%.2f");
		isChanged |= ImGui::DragFloat(U8("揺れの時間"), &param.shakeTime, 0.01f, 0.0f, 5.0f, "%.2f");
		isChanged |= ImGui::DragFloat(U8("揺れの強さ"), &param.shakePower, 0.1f, 0.0f, 50.0f, "%.1f");
		ImGui::TreePop();
	}

	int side = static_cast<int>(param.fixedSide);
	ImGui::Text(U8("置く側"));
	ImGui::SameLine();
	isChanged |= ImGui::RadioButton(U8("右"), &side, 1);
	ImGui::SameLine();
	isChanged |= ImGui::RadioButton(U8("左"), &side, -1);
	ImGui::SameLine();
	isChanged |= ImGui::RadioButton(U8("近い側"), &side, 0);
	param.fixedSide = static_cast<float>(side);
	ImGui::PopItemWidth();

	return isChanged;
}

void CameraEventEditor::DrawTest(PlayerCamera& camera, const std::string& type, const Vector3& enemyPos, const Vector3& neckPos, bool hasTarget)
{
	ImGui::SetNextItemWidth(kItemWidth);
	ImGui::DragFloat(U8("演出の長さ"), &testDuration_, 0.05f, 0.1f, 10.0f, U8("%.2f秒"));
	ImGui::Checkbox(U8("敵の首を狙う(オフなら足元)"), &isUseNeck_);

	//登場演出の場面は着地点などが要るので、単体では再生しない
	const bool isIntroType = (type == "Intro" || type == "IntroJump");
	ImGui::BeginDisabled(!hasTarget || isIntroType);
	if (ImGui::Button(U8("この場面を再生")))
	{
		camera.StartEvent(type, isUseNeck_ ? neckPos : enemyPos, testDuration_);
		camera.debugEndTimer_ = testDuration_;
	}
	ImGui::EndDisabled();
	ImGui::SameLine();
	ImGui::BeginDisabled(!camera.event_.isActive);
	if (ImGui::Button(U8("止める")))
	{
		camera.EndEvent();
	}
	ImGui::EndDisabled();
	if (isIntroType)
	{
		ImGui::TextDisabled(U8("※登場演出の場面は「ボスの登場演出を再生」から試す"));
	}
	else if (!hasTarget)
	{
		ImGui::TextDisabled(U8("※試す相手の敵がいません"));
	}
}

void CameraEventEditor::DrawCsv(PlayerCamera& camera, const std::wstring& csvPath)
{
	if (ImGui::Button(U8("今の値をCSVに保存")))
	{
		saveMessage_ = SaveCameraEventParams(csvPath, camera.eventParams_) ? U8("保存しました") : U8("保存に失敗しました");
	}
	ImGui::SameLine();
	if (ImGui::Button(U8("CSVを再読み込み")))
	{
		camera.SetEventParams(LoadCameraEventParams(csvPath));
		saveMessage_ = U8("読み直しました");
	}
	if (!saveMessage_.empty())
	{
		ImGui::SameLine();
		ImGui::Text("%s", saveMessage_.c_str());
	}
}

void CameraEventEditor::SelectPlayingType(const PlayerCamera& camera)
{
	const bool isActive = camera.event_.isActive;
	const bool isStarted = isActive && (!wasEventActive_ || camera.event_.type != lastEventType_);
	if (isStarted)
	{
		const int index = FindTypeIndex(camera.event_.type);
		if (index != -1) typeIndex_ = index;
	}

	wasEventActive_ = isActive;
	lastEventType_ = camera.event_.type;
}

void CameraEventEditor::CollectEventTypes(const PlayerCamera& camera)
{
	eventTypes_.clear();
	for (const auto& [type, param] : camera.eventParams_)
	{
		if (type.empty() || type[0] == '#') continue;
		eventTypes_.push_back(type);
	}
	std::sort(eventTypes_.begin(), eventTypes_.end());
}

int CameraEventEditor::FindTypeIndex(const std::string& type) const
{
	auto it = std::find(eventTypes_.begin(), eventTypes_.end(), type);
	if (it == eventTypes_.end()) return -1;
	return static_cast<int>(it - eventTypes_.begin());
}
