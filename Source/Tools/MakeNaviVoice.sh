#!/bin/bash
# ナビゲーターのセリフのCSVから、VOICEVOX(暁記ミタマ)で声のwavを作る
# 使い方: VOICEVOXを起動してから、2026_Winterフォルダで bash Tools/MakeNaviVoice.sh data/CSV/Tutorial_Navi.csv
# Read列を読み上げ、Style列の言い方で、Path列の場所に書き出す

CSV="$1"
ENGINE="http://127.0.0.1:50021"
SPEED=1.05

if [ -z "$CSV" ]; then
	echo "CSVのパスを指定してください"
	exit 1
fi

if ! curl -s -m 5 "$ENGINE/version" > /dev/null; then
	echo "VOICEVOXが起動していません"
	exit 1
fi

# 日本語をそのまま引数で渡すと文字化けするので、全部%XXにしてから渡す
urlencode() {
	printf '%s' "$1" | od -An -tx1 -v | tr -d ' \n' | sed 's/../%&/g'
}

style_id() {
	case "$1" in
		"怒り") echo 123 ;;
		"哀しみ") echo 124 ;;
		"ささやき") echo 125 ;;
		*) echo 122 ;;
	esac
}

iconv -f cp932 -t utf-8 "$CSV" | tr -d '\r' | {
	read -r header
	IFS=',' read -ra cols <<< "$header"
	for i in "${!cols[@]}"; do
		case "${cols[$i]}" in
			Read) readCol=$i ;;
			Style) styleCol=$i ;;
			Path) pathCol=$i ;;
		esac
	done

	while IFS=',' read -ra row; do
		[[ "${row[0]}" == \#* ]] && continue
		text="${row[$readCol]}"
		path="${row[$pathCol]}"
		[ -z "$text" ] || [ -z "$path" ] && continue

		id=$(style_id "${row[$styleCol]}")
		mkdir -p "$(dirname "$path")"

		curl -s -X POST "$ENGINE/audio_query?speaker=$id&text=$(urlencode "$text")" \
			| sed "s/\"speedScale\":[0-9.]*/\"speedScale\":$SPEED/" \
			| curl -s -X POST -H "Content-Type: application/json" --data-binary @- "$ENGINE/synthesis?speaker=$id" -o "$path"
		echo "$path : $text"
	done
}
