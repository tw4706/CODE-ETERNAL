#!/bin/bash
# 説明カードの動画(data/Movie)を、ゲームを決めた入力で動かして録り直す
# 使い方: Release x64 でビルドしてから、2026_Winterフォルダで bash Tools/MakeTutorialMovie.sh [disguise] [parry]
# 名前を書かなければ全部録る。動き方は Scene/Game/Event/TutorialMovieRecorder.cpp で決めている

EXE="x64/Release/2026_Winter.exe"

if [ ! -f "$EXE" ]; then
	echo "$EXE がありません。Release x64 でビルドしてください"
	exit 1
fi

names=("$@")
[ ${#names[@]} -eq 0 ] && names=(disguise parry)

mkdir -p data/Movie
for name in "${names[@]}"; do
	case "$name" in
		disguise) out="Tutorial_Disguise" ;;
		parry) out="Tutorial_Parry" ;;
		*) echo "$name は録れません(disguise/parry)"; continue ;;
	esac

	frames="$(mktemp -d)"
	"$EXE" -record "$name" "$(cygpath -w "$frames")"

	if [ ! -f "$frames/00000.png" ]; then
		echo "$name : 画像が保存されませんでした"
		rm -rf "$frames"
		continue
	fi

	ffmpeg -y -loglevel error -framerate 60 -i "$frames/%05d.png" \
		-vf "scale=960:540,fps=30" -c:v libx264 -pix_fmt yuv420p -crf 20 -movflags +faststart -an \
		"data/Movie/$out.mp4"
	echo "data/Movie/$out.mp4 : $(ls "$frames" | wc -l) フレーム"
	rm -rf "$frames"
done
