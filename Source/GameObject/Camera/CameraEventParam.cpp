#include "CameraEventParam.h"
#include "CSV.h"
#include "Angle.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include <vector>

std::unordered_map<std::string, CameraEventParam> LoadCameraEventParams(const std::wstring& path)
{
	const CSV::Table csv = CSV::Read(path);

	std::unordered_map<std::string, CameraEventParam> params;
	if (csv.empty()) return params;

	//列名から列番号を一度だけ調べておく
	auto column = [&csv](const std::string& name)
		{
			int index = CSV::FindColumn(csv, name);
			assert(index != -1 && "CameraEventParam.csvに列がありません");
			return index;
		};
	const int typeCol = column("Type");
	const int sideDistanceCol = column("SideDistance");
	const int backDistanceCol = column("BackDistance");
	const int heightCol = column("Height");
	const int targetHeightCol = column("TargetHeight");
	const int targetRateCol = column("TargetRate");
	const int blendTimeCol = column("BlendTime");
	const int returnTimeCol = column("ReturnTime");
	const int pushInRateCol = column("PushInRate");
	const int pushInFovDegCol = column("PushInFovDeg");
	const int syncStartFrameCol = column("SyncStartFrame");
	const int syncEndFrameCol = column("SyncEndFrame");
	const int startShakeTimeCol = column("StartShakeTime");
	const int startShakePowerCol = column("StartShakePower");
	const int shakeIntervalCol = column("ShakeInterval");
	const int shakeTimeCol = column("ShakeTime");
	const int shakePowerCol = column("ShakePower");
	const int isShakeOnStartCol = column("IsShakeOnStart");
	const int fixedSideCol = column("FixedSide");

	//2行目からが場面1つずつのデータ
	for (size_t i = 1; i < csv.size(); ++i)
	{
		const CSV::Row& row = csv[i];
		auto toFloat = [&row](int col) { return CSV::ToFloat(CSV::GetCell(row, col)); };

		CameraEventParam param;
		param.sideDistance = toFloat(sideDistanceCol);
		param.backDistance = toFloat(backDistanceCol);
		param.height = toFloat(heightCol);
		param.targetHeight = toFloat(targetHeightCol);
		param.targetRate = toFloat(targetRateCol);
		param.blendTime = toFloat(blendTimeCol);
		param.returnTime = toFloat(returnTimeCol);
		param.pushInRate = toFloat(pushInRateCol);
		param.pushInFov = DegToRad(toFloat(pushInFovDegCol));
		param.syncStartFrame = toFloat(syncStartFrameCol);
		param.syncEndFrame = toFloat(syncEndFrameCol);
		param.startShakeTime = toFloat(startShakeTimeCol);
		param.startShakePower = toFloat(startShakePowerCol);
		param.shakeInterval = toFloat(shakeIntervalCol);
		param.shakeTime = toFloat(shakeTimeCol);
		param.shakePower = toFloat(shakePowerCol);
		param.isShakeOnStart = CSV::ToInt(CSV::GetCell(row, isShakeOnStartCol)) != 0;
		param.fixedSide = toFloat(fixedSideCol);

		params[CSV::GetCell(row, typeCol)] = param;
	}

	return params;
}

namespace
{
	//1行をカンマで分ける
	std::vector<std::string> SplitComma(const std::string& line)
	{
		std::vector<std::string> cells;
		std::stringstream ss(line);
		std::string cell;
		while (std::getline(ss, cell, ',')) cells.push_back(cell);
		return cells;
	}

	//数値を文字列にする
	std::string ToText(float value)
	{
		std::ostringstream ss;
		ss << value;
		return ss.str();
	}

	//列名に合う値を文字列にする
	std::string GetParamText(const CameraEventParam& param, const std::string& column)
	{
		constexpr float kRadToDeg = 180.0f / DX_PI_F;
		if (column == "SideDistance") return ToText(param.sideDistance);
		if (column == "BackDistance") return ToText(param.backDistance);
		if (column == "Height") return ToText(param.height);
		if (column == "TargetHeight") return ToText(param.targetHeight);
		if (column == "TargetRate") return ToText(param.targetRate);
		if (column == "BlendTime") return ToText(param.blendTime);
		if (column == "ReturnTime") return ToText(param.returnTime);
		if (column == "PushInRate") return ToText(param.pushInRate);
		if (column == "PushInFovDeg") return ToText(param.pushInFov * kRadToDeg);
		if (column == "SyncStartFrame") return ToText(param.syncStartFrame);
		if (column == "SyncEndFrame") return ToText(param.syncEndFrame);
		if (column == "StartShakeTime") return ToText(param.startShakeTime);
		if (column == "StartShakePower") return ToText(param.startShakePower);
		if (column == "ShakeInterval") return ToText(param.shakeInterval);
		if (column == "ShakeTime") return ToText(param.shakeTime);
		if (column == "ShakePower") return ToText(param.shakePower);
		if (column == "IsShakeOnStart") return param.isShakeOnStart ? "1" : "0";
		if (column == "FixedSide") return ToText(param.fixedSide);
		return "0";
	}
}

bool SaveCameraEventParams(const std::wstring& path, const std::unordered_map<std::string, CameraEventParam>& params)
{
	//元のファイルを行ごとに読む
	std::ifstream readFile(path, std::ios::binary);
	if (!readFile) return false;
	std::stringstream buffer;
	buffer << readFile.rdbuf();
	readFile.close();

	const std::string text = buffer.str();
	const bool isCrlf = text.find('\r') != std::string::npos;

	std::vector<std::string> lines;
	std::stringstream ss(text);
	std::string line;
	while (std::getline(ss, line))
	{
		if (!line.empty() && line.back() == '\r') line.pop_back();
		lines.push_back(line);
	}
	if (lines.empty()) return false;

	//1行目は列名
	const std::vector<std::string> columns = SplitComma(lines[0]);

	//場面の行だけ今の値で書き直す
	for (size_t i = 1; i < lines.size(); ++i)
	{
		std::vector<std::string> cells = SplitComma(lines[i]);
		if (cells.empty() || cells[0].empty() || cells[0][0] == '#') continue;

		auto it = params.find(cells[0]);
		if (it == params.end()) continue;

		std::string newLine = cells[0];
		for (size_t column = 1; column < columns.size(); ++column)
		{
			newLine += "," + GetParamText(it->second, columns[column]);
		}
		lines[i] = newLine;
	}

	//書き出す
	std::ofstream writeFile(path, std::ios::binary | std::ios::trunc);
	if (!writeFile) return false;
	const char* newLineCode = isCrlf ? "\r\n" : "\n";
	for (const std::string& writeLine : lines)
	{
		writeFile << writeLine << newLineCode;
	}
	return true;
}
