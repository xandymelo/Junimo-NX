#!/bin/bash
# Recompila e roda todos os testes que não abrem o jogo (cerca de um minuto).   uso: ./testar.sh [ramo]      padrão: cartao (o que está no Switch)
# ./testar.sh jogo <pasta de mods> [fazenda]   abre o jogo do Mac numa cópia descartável e carrega a fazenda
set -uo pipefail; cd "$(dirname "$0")"; H=$PWD; export DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_CLI_UI_LANGUAGE=en
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
if [ "${1:-}" = jogo ]; then
  G="$H/trabalho/jogo-mac/Contents/MacOS"; dotnet build tests/LoadSaveProbe -c Release -p:G="$G" -o "$T/b" >"$T/log" 2>&1 || { tail -5 "$T/log"; exit 1; }
  mkdir "$T/LoadSaveProbe"; cp "$T/b/LoadSaveProbe.dll" tests/LoadSaveProbe/manifest.json "$T/LoadSaveProbe/"; cp -Rc trabalho/jogo-mac "$T/run"
  PROBE_SAVE=${3:-lamoshi_396603038} LIMIT=170 tests/memory-mac.sh "$T/run" teste "$(cd "$2" && pwd)" "$T/LoadSaveProbe"; grep -hE 'Loaded [0-9]+ mods|loaded save' "$T"/run-teste.*/home/.config/StardewValley/ErrorLogs/SMAPI-latest.txt; exit
fi
export R=$H/prs/ramos/${1:-cartao} CONTENT="$HOME/Library/Application Support/Steam/steamapps/common/Stardew Valley/Contents/Resources/Content"
B=trabalho/bin; SD=sampi/pokemon/sd/switch/smapi-nx; export MOD=$H/sampi/perfis/outros/Mods/PelipperSwitchCompat/PelipperSwitchCompat.dll
[ -d "$R" ] || { echo "ramo sem pasta: $R"; exit 2; }; mkdir -p "$R/build/harmony-nx"; cp $SD/game/0Harmony.dll "$R/build/harmony-nx/"
# compila (em paralelo, cada projeto na própria pasta)
b() { dotnet build "$1" -c Release -o "$2" > "$T/build-$(basename "$2")" 2>&1 || { echo "FAIL build $1"; grep -m3 'error' "$T/build-$(basename "$2")"; }; }
b "$R/runtime/SmapiNx.Boot" "$T/boot" & for p in BootCheck QuestWriteCheck SaveReadCheck SampiCheck; do b tests/$p $B/$p & done; wait
S=$(cat logs-switch/ultimo-backup-perfis)/pokemon/Saves; F=(); for d in "$S"/{barra,lamoshi,moshi}_*; do F+=("$d/$(basename "$d")"); done
P=$(pkg-config --cflags --libs freetype2 2>/dev/null || echo "-I/opt/homebrew/include/freetype2 -L/opt/homebrew/lib -lfreetype")
( cc -Wall -Wextra -fsanitize=address,undefined -Iseletor/source -o "$T/m" seletor/tests/test_mods.c seletor/source/{mods,setup}.c && "$T/m" ) > "$T/1-tela" 2>&1 &
( cc -Iseletor/source -o "$T/p" seletor/tests/preview.c seletor/source/{ui,mods}.c $P -lm && "$T/p" "/System/Library/Fonts/Supplemental/Arial.ttf" mods-pokemon trabalho/tela.ppm 0 ) > "$T/2-toque" 2>&1 &
bash tests/BootCheck/run.sh $B/BootCheck/BootCheck "$T/boot" xy pads server > "$T/3-boot" 2>&1 &
$B/QuestWriteCheck/QuestWriteCheck $SD/game - x > "$T/4-missao" 2>&1 &
bash tests/save-read.sh $B/SaveReadCheck/SaveReadCheck sampi/perfis/outros/home/smapi-nx-aot "${F[@]}" > "$T/5-saves" 2>&1 &
bash tests/llvm-choice.sh "$R/turbo/build_turbo.sh" > "$T/6-llvm" 2>&1 &
( cp -Rc $SD "$T/sd"; cp "$T/boot/SmapiNx.Boot.dll" "$T/sd/game/"; cp -c sampi/launchers/pokemon-68-saves.nro "$T/sd/smapi_nx.nro"; dotnet $B/SampiCheck/SampiCheck.dll "$T/sd" ) > "$T/7-pacote" 2>&1 &
wait; bad=0
for f in "$T"/[1-7]-*; do ok=$(grep -c '^PASS' "$f"); no=$(grep -c '^FAIL' "$f"); echo "$(basename "$f"): $ok certos, $no com falha"; if [ $no -gt 0 ] || [ $ok = 0 ]; then bad=1; if [ $no -gt 0 ]; then grep '^FAIL' "$f" | cut -c1-250; else tail -4 "$f" | cut -c1-250; fi; fi; done
exit $bad
