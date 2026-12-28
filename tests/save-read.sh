#!/bin/bash
# usage: save-read.sh <SaveReadCheck exe> <cache folder> <save file...>   both readers in parallel, short output
X=$1 C=$2; shift 2; H=$(cd "$(dirname "$0")/.." && pwd); export CONTENT="$HOME/Library/Application Support/Steam/steamapps/common/Stardew Valley/Contents/Resources/Content"
T=$(mktemp -d); G=$H/sampi/pokemon/sd/switch/smapi-nx/game
"$X" "$G" - reflection "$@" > $T/1 2>&1 & "$X" "$G" "$C" generated "$@" > $T/2 2>&1 & wait; cut -c1-600 $T/1; echo =====; cut -c1-600 $T/2
