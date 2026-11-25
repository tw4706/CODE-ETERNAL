#pragma once
#include <string>
#include <vector>

/// <summary>
/// CSVを読み込むための関数
/// 読み込みは「行と列の文字列にする」ところまでを共通で行い、
/// 何の構造体に入れるかは使う側(LoadPlayerParamなど)で決める
/// </summary>
namespace CSV
{
	//1行分のセル
	using Row = std::vector<std::string>;

	//ファイル全体(1行目は列名)
	using Table = std::vector<Row>;

	/// <summary>
	/// CSVファイルを行と列に分けて読み込む
	/// #で始まる行と空の行は飛ばす。""で囲まれたセルの中のカンマはセルの一部として扱う
	/// </summary>
	/// <param name="path">ファイルのパス</param>
	/// <returns>読み込んだ表。開けなかった場合は空</returns>
	Table Read(const std::wstring& path);

	/// <summary>
	/// 1列目がkeyの行を探す
	/// </summary>
	/// <returns>見つかった行。なければnullptr</returns>
	const Row* FindRow(const Table& table, const std::string& key);

	/// <summary>
	/// 1行目の列名から列番号を探す
	/// </summary>
	/// <returns>列番号。なければ-1</returns>
	int FindColumn(const Table& table, const std::string& name);

	/// <summary>
	/// 行から指定した列のセルを取り出す
	/// </summary>
	/// <returns>セルの文字列。列が足りない場合は空文字</returns>
	const std::string& GetCell(const Row& row, int column);

	/// <summary>
	/// セルの文字列を整数にする
	/// </summary>
	int ToInt(const std::string& cell);

	/// <summary>
	/// セルの文字列を小数にする
	/// </summary>
	float ToFloat(const std::string& cell);

	/// <summary>
	/// セルの文字列をワイド文字列にする
	/// UTF-8として読めなければShift-JISとして読む
	/// </summary>
	std::wstring ToWString(const std::string& cell);

	/// <summary>
	/// Key,Value形式のCSVから整数を取り出す
	/// </summary>
	int GetInt(const Table& table, const std::string& key);

	/// <summary>
	/// Key,Value形式のCSVから小数を取り出す
	/// </summary>
	float GetFloat(const Table& table, const std::string& key);
}
