#!/bin/bash
# Fazenda com Pokémon: salva uma noite sem o mod, religa, salva outra noite e compara os dados. Só em cópias.   uso: run.sh <pasta do save>
set -uo pipefail; H=$(cd "$(dirname "$0")/../.." && pwd); SV=$(cd "$1" && pwd); N=$(basename "$SV"); T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; G=$H/trabalho/jogo-mac/Contents/MacOS
dotnet build "$H/tests/PelipperProbe" -c Release -p:G="$G" -o "$T/b" > "$T/log" 2>&1 || { tail -5 "$T/log"; exit 2; }
mkdir "$T/PelipperProbe"; cp "$T/b/PelipperProbe.dll" "$T/PelipperProbe/"; python3 -I -c 'import json,sys; m=json.load(open(sys.argv[1],encoding="utf-8-sig")); m.pop("Dependencies",None); json.dump(m,open(sys.argv[2],"w"))' "$H/tests/PelipperProbe/manifest.json" "$T/PelipperProbe/manifest.json"
OFF=(CustomCompanions "Wild Animals" DynamicReflections MoreGrass "\[MG\] Flowergrass and Snowfields - Vanilla" RealClock InfiniteZoom LookupAnything HorseSqueeze MailFrameworkMod)
noite() { local r=$1 from=$2; shift 2; cp -Rc "$H/trabalho/jogo-mac" "$T/$r"; cp -R "$from" "$T/$r/home/.config/StardewValley/Saves/"; chmod -R u+w "$T/$r/home"
  PROBE_SAVE=$N LIMIT=160 "$H/tests/memory-mac.sh" "$T/$r" x "$H/mods-pokemon" "$T/PelipperProbe" "${OFF[@]}" "$@" | grep -E 'sleeping|saved|ERROR' | cut -c1-200; }
echo "== noite sem Pokémon"; noite sem "$SV" PelipperTown.Mod SpaceCore; A=$(echo "$T"/sem-x.*)/home/.config/StardewValley/Saves/$N
echo "== noite com Pokémon de novo"; noite com "$A"; C=$(echo "$T"/com-x.*)/home/.config/StardewValley/Saves/$N
python3 -I "$H/tests/pokemon-desligado/compara.py" "$SV/$N" "$A/$N" "$C/$N"
