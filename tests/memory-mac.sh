#!/bin/bash
# usage: memory-mac.sh <isolated run> <label> <mods folder> <probe folder> [mod folders to leave out...]
R=$1; N=$2; M=$3; B=$4; shift 4; W="$R-$N.$$"; cp -Rc "$R" "$W"; mkdir "$W/Mods"; X=(); for m in "$@"; do X+=(--exclude="/$m"); done; rsync -a "${X[@]}" "$M/" "$W/Mods/"; cp -R "$B" "$W/Mods/"
L="$W/home/.config/StardewValley/ErrorLogs/SMAPI-latest.txt"; cd "$W/Contents/MacOS"
env HOME="$W/home" XDG_CONFIG_HOME="$W/home/.config" XDG_DATA_HOME="$W/home/.local" ./StardewModdingAPI --no-terminal --mods-path "$W/Mods" >/dev/null 2>&1 </dev/null & P=$!
for i in $(seq 1 ${LIMIT:-240}); do sleep .5; grep -q 'PROBE done' "$L" 2>/dev/null && break; kill -0 $P 2>/dev/null || break; done; kill -9 $P 2>/dev/null; wait $P 2>/dev/null
echo "## $N"; grep -h 'PROBE' "$L" | grep -v done | sed 's/.*PROBE //'; grep -hE ' ERROR ' "$L" | grep -v Steam | cut -c1-200 | head -3
