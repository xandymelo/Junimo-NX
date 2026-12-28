#!/bin/bash
# Assembles the SVPC-NX SD card folder from: official release zips, the user's own Steam game and a mods folder.
# Only reads the inputs; writes only to <out>, which must not exist yet.
# usage: build.sh <SVPC-NX zip> <SMAPI installer zip> <mods folder> <out>
set -euo pipefail
SVPC=$1 SMAPI=$2 MODS=$3 OUT=$4
GAME="${GAME:-$HOME/Library/Application Support/Steam/steamapps/common/Stardew Valley/Contents}"
[ ! -e "$OUT" ] || { echo "output already exists: $OUT"; exit 1; }
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
mkdir -p "$OUT"
unzip -q "$SVPC" -d "$OUT"
APP="$OUT/switch/SVPC-NX"
# SMAPI: the Windows build, which is the one the SVPC-NX patcher targets
unzip -q "$SMAPI" -d "$T/i"; unzip -q "$T/i"/*/internal/windows/install.dat -d "$T/s"
cp "$T/s/StardewModdingAPI.dll" "$APP/"; cp -R "$T/s/smapi-internal" "$APP/"
# game files listed in the SVPC-NX README
for f in BmFont.dll CPExtBmFont.dll GalaxyCSharp.dll Lidgren.Network.dll MonoGame.Framework.dll SkiaSharp.dll \
  "Stardew Valley.deps.json" "Stardew Valley.dll" StardewValley.GameData.dll Steamworks.NET.dll \
  System.Data.HashFunction.Core.dll System.Data.HashFunction.Interfaces.dll System.Data.HashFunction.xxHash.dll TextCopy.dll xTile.dll; do
  cp "$GAME/MacOS/$f" "$APP/"
done
# SMAPI's installer creates this file as a copy of the game's
cp "$GAME/MacOS/Stardew Valley.deps.json" "$APP/StardewModdingAPI.deps.json"
cp -R "$GAME/Resources/Content" "$APP/Content"
# mods, without Vortex leftovers and the AutoFish copy nested in GMCM (SMAPI never loads a mod inside a mod)
rsync -a --exclude='*.vortex_backup' --exclude='AutoFish-*' --exclude='UIInfoSuite2/data/*_[0-9]*.json' --exclude='.DS_Store' --exclude='._*' "$MODS/" "$APP/Mods/"
FISH="$APP/Mods/VisibleFish/showFishInWater.dll"
if [ -f "$FISH" ]; then DOTNET_ROOT=/opt/homebrew/opt/dotnet/libexec dotnet run --project "$(dirname "$0")/tools/FixVisibleFish" -c Release -- "$FISH"; fi
xattr -cr "$OUT"
echo "done: $OUT"
