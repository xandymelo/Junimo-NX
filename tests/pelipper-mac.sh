#!/bin/bash
# usage: pelipper-mac.sh <isolated run: Contents, Mods, home> <extra mod folder>...   Runs on throw-away copies of mods and saves.
R=$1; shift; cp -Rc "$R" "$R-pt.$$"; W="$R-pt.$$"; trap 'rm -rf "$W"' EXIT; rm -rf "$W/ModsV" "$W/Mods/LoadSaveProbe"; for m in "$@"; do cp -Rc "$m" "$W/Mods/"; done
L="$W/home/.config/StardewValley/ErrorLogs/SMAPI-latest.txt"; rm -f "$L"; cd "$W/Contents/MacOS"
env HOME="$W/home" XDG_CONFIG_HOME="$W/home/.config" XDG_DATA_HOME="$W/home/.local" PROBE_SAVE=lamoshi_396603038 ./StardewModdingAPI --no-terminal --mods-path "$W/Mods" >/dev/null 2>&1 </dev/null & P=$!
for i in $(seq 1 160); do sleep .5; grep -q 'PROBE done' "$L" 2>/dev/null && break; kill -0 $P 2>/dev/null || { echo "game ended"; break; }; done; kill -9 $P 2>/dev/null; wait $P 2>/dev/null
grep -hE 'PROBE ' "$L" | sed 's/.*PROBE //'; echo "-- errors/warnings"; grep -hE ' (ERROR|WARN|ALERT) ' "$L" | grep -v PROBE | cut -c1-320 | sort | uniq -c | sort -rn | head -20; cp "$L" "$R.log" 2>/dev/null
grep -q 'PROBE FAIL' "$L" && exit 1; grep -q 'PROBE done' "$L"
