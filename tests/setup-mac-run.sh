#!/bin/bash
# usage: setup-mac-run.sh <new folder>   Isolated copy of the Steam game + SMAPI (own HOME, copy of the lamoshi save). Never touches the real install or saves.
set -euo pipefail; R=$1; H=$(cd "$(dirname "$0")/.." && pwd); [ ! -e "$R" ] || { echo "exists: $R"; exit 1; }; mkdir -p "$R/home/.config/StardewValley/Saves" "$R/home/.local"
cp -Rc "$HOME/Library/Application Support/Steam/steamapps/common/Stardew Valley/Contents" "$R/Contents"; T=$(mktemp -d)
unzip -q "$H/vendor/SMAPI-4.5.2-installer.zip" -d "$T/i"; unzip -q "$T/i"/*/internal/macOS/install.dat -d "$T/s"; rsync -a --exclude=Mods "$T/s/" "$R/Contents/MacOS/"
cp "$R/Contents/MacOS/Stardew Valley.deps.json" "$R/Contents/MacOS/StardewModdingAPI.deps.json"; chmod +x "$R/Contents/MacOS/StardewModdingAPI"
echo '{ "CheckForUpdates": false, "ListenForConsoleInput": false }' > "$R/Contents/MacOS/smapi-internal/config.user.json"
cp -R "$H"/backup-saves-switch-2026-12-27/Xandy/lamoshi_396603038 "$R/home/.config/StardewValley/Saves/"; chmod -R u+w "$R/home"; xattr -cr "$R" 2>/dev/null || true
