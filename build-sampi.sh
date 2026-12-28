#!/bin/bash
# macOS port of SAMPI-NX's Build-Core.ps1 (steps 1-3): assembles <work>/sd from the release payload, the user's own Steam
# game and a mods folder. Only reads the inputs; <work>/sd must not exist. The native compile is build-sampi-turbo.sh.
# usage: build-sampi.sh <unzipped SMAPI-NX-Builder> <savecode for macOS> <mods folder> <work>
set -euo pipefail
KIT=$1 SAVECODE=$2 MODS=$3 W=$4
GAME="${GAME:-$HOME/Library/Application Support/Steam/steamapps/common/Stardew Valley/Contents}"
[ ! -e "$W/sd" ] || { echo "output already exists: $W/sd"; exit 1; }
A="$W/sd/switch/smapi-nx"; G="$A/game"
mkdir -p "$A" "$W/sd/tmp"; cp -R "$KIT/payload/SD/switch/smapi-nx/" "$A/"; mkdir -p "$A/home/.config" "$A/home/.local/share" "$G/Mods"
for f in BmFont CPExtBmFont GalaxyCSharp Lidgren.Network MonoGame.Framework SkiaSharp "Stardew Valley" StardewValley.GameData Steamworks.NET \
  System.Data.HashFunction.Core System.Data.HashFunction.Interfaces System.Data.HashFunction.xxHash TextCopy xTile; do
  [ -e "$G/$f.dll" ] || cp "$GAME/MacOS/$f.dll" "$G/"
done
cp "$GAME/MacOS/Stardew Valley.deps.json" "$G/"; cp "$GAME/MacOS/Stardew Valley.deps.json" "$G/StardewModdingAPI.deps.json"
cp -Rc "$GAME/Resources/Content" "$G/Content"
rsync -a --exclude='SVPC-NX.SwitchHelper' --exclude=ConsoleCommands --exclude=SaveBackup --exclude='UIInfoSuite2/data/*_[0-9]*.json' --exclude='.DS_Store' --exclude='._*' "$MODS/" "$G/Mods/"
"$SAVECODE" "$G" "$G/Mods" "$A/home/smapi-nx-aot" 2>&1 | grep -v 'XmlSerializer: code' || true
xattr -cr "$W/sd"; echo "assembled: $A"
