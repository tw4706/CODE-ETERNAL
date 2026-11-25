#include "CSV.h"
#include <fstream>
#include <cstdlib>
#include <cassert>
#include <Windows.h>

namespace
{
	//UTF-8で保存されたCSVの先頭に付く印
	const std::string kUtf8Bom = "\xEF\xBB\xBF";

	/// <summary>
	/// 1行をカンマで分ける
	/// ""で囲まれた中のカンマは区切りにしない。""の中の""は"1文字として扱う
	/// </summary>
	CSV::Row SplitLine(const std::string& line)
	{
		CSV::Row row;
		std::string cell;
		bool isInQuotes = false;

		for (size_t i = 0; i < line.size(); ++i)
		{
			char c = line[i];

			if (c == '"')
			{
				//囲みの中で""が続いたら"という文字
				if (isInQuotes && i + 1 < line.size() && line[i + 1] == '"')
				{
					cell += '"';
					++i;
				}
				else
				{
					isInQuotes = !isInQuotes;
				}
			}
			else if (c == ',' && !isInQuotes)
			{
				row.push_back(cell);
				cell.clear();
			}
			else
			{
				cell += c;
			}
		}
		row.push_back(cell);

		return row;
	}

	/// <summary>
	/// 全部のセルが空の行かどうか
	/// </summary>
	bool IsEmptyRow(const CSV::Row& row)
	{
		for (const auto& cell : row)
		{
			if (!cell.empty()) return false;
		}
		return true;
	}
}

CSV::Table CSV::Read(const std::wstring& path)
{
	Table table;

	std::ifstream ifs(path);
	assert(ifs.is_open() && "CSVファイルが開けません");
	if (!ifs.is_open()) return table;

	std::string line;
	bool isFirstLine = true;
	while (std::getline(ifs, line))
	{
		//UTF-8で保存されていた場合は先頭の印を外す
		if (isFirstLine && line.compare(0, kUtf8Bom.size(), kUtf8Bom) == 0)
		{
			line.erase(0, kUtf8Bom.size());
		}
		isFirstLine = false;

		//改行コードがCRLFのときに残る\rを外す
		if (!line.empty() && line.back() == '\r') line.pop_back();

		//空の行とコメントの行は飛ばす
		if (line.empty() || line[0] == '#') continue;

		Row row = SplitLine(line);
		if (IsEmptyRow(row)) continue;

		table.push_back(std::move(row));
	}

	return table;
}

const CSV::Row* CSV::FindRow(const Table& table, const std::string& key)
{
	for (const auto& row : table)
	{
		if (!row.empty() && row[0] == key) return &row;
	}
	return nullptr;
}

int CSV::FindColumn(const Table& table, const std::string& name)
{
	if (table.empty()) return -1;

	//1行目が列名
	const Row& header = table[0];
	for (int i = 0; i < static_cast<int>(header.size()); ++i)
	{
		if (header[i] == name) return i;
	}
	return -1;
}

const std::string& CSV::GetCell(const Row& row, int column)
{
	static const std::string kEmpty;

	if (column < 0 || column >= static_cast<int>(row.size())) return kEmpty;
	return row[column];
}

int CSV::ToInt(const std::string& cell)
{
	assert(!cell.empty() && "CSVのセルが空です");

	char* end = nullptr;
	long value = std::strtol(cell.c_str(), &end, 10);

	//最後まで数値として読めなければ書き間違い
	assert(end != cell.c_str() && *end == '\0' && "CSVのセルが整数ではありません");
	return static_cast<int>(value);
}

float CSV::ToFloat(const std::string& cell)
{
	assert(!cell.empty() && "CSVのセルが空です");

	char* end = nullptr;
	float value = std::strtof(cell.c_str(), &end);

	//最後まで数値として読めなければ書き間違い
	assert(end != cell.c_str() && *end == '\0' && "CSVのセルが数値ではありません");
	return value;
}

std::wstring CSV::ToWString(const std::string& cell)
{
	if (cell.empty()) return std::wstring();

	const int srcSize = static_cast<int>(cell.size());

	//UTF-8として読めなければShift-JISとして読む
	UINT codePage = CP_UTF8;
	int size = MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS, cell.c_str(), srcSize, nullptr, 0);
	if (size == 0)
	{
		codePage = CP_ACP;
		size = MultiByteToWideChar(codePage, 0, cell.c_str(), srcSize, nullptr, 0);
	}

	std::wstring result(size, L'\0');
	MultiByteToWideChar(codePage, 0, cell.c_str(), srcSize, result.data(), size);
	return result;
}

int CSV::GetInt(const Table& table, const std::string& key)
{
	const Row* pRow = FindRow(table, key);
	assert(pRow && "CSVにキーがありません");
	if (!pRow) return 0;

	return ToInt(GetCell(*pRow, 1));
}

float CSV::GetFloat(const Table& table, const std::string& key)
{
	const Row* pRow = FindRow(table, key);
	assert(pRow && "CSVにキーがありません");
	if (!pRow) return 0.0f;

	return ToFloat(GetCell(*pRow, 1));
}
