#!/usr/bin/env bash
# Builds out/stardew-mods.nro in a container. Uses the image of builder/build.sh (builder/Dockerfile.turbo).
#   native/mod-menu/build.sh [icon.jpg]      environment: DOCKER ("docker"), IMAGE ("smapi-nx-turbo:local")
# The icon is optional and never part of this repository when it comes from the game. Files go through pipes, so no folder is mounted.
set -euo pipefail
ICON=""; [ $# = 0 ] || ICON="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
cd "$(dirname "$0")"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; mkdir -p out
cp source/*.[ch] "$T/"; [ -z "$ICON" ] || cp "$ICON" "$T/icon.jpg"
COPYFILE_DISABLE=1 tar -C "$T" -cf - . | ${DOCKER:-docker} run -i --rm --network none --platform linux/amd64 "${IMAGE:-smapi-nx-turbo:local}" bash -ec '
D=/opt/devkitpro; P=$D/portlibs/switch; mkdir /b; cd /b; tar xf - >&2; I=$D/libnx/default_icon.jpg; [ ! -f icon.jpg ] || I=icon.jpg
$D/devkitA64/bin/aarch64-none-elf-gcc -O2 -Wall -Wextra -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE -D__SWITCH__ -I$D/libnx/include -I$P/include -I$P/include/freetype2 -specs=$D/libnx/switch.specs *.c -o m.elf -L$P/lib -L$D/libnx/lib -Wl,--start-group -lfreetype -lharfbuzz -lpng -lbz2 -lz -lnx -lstdc++ -lm -Wl,--end-group >&2
$D/tools/bin/nacptool --create "Stardew com mods" "Junimo-NX" 1.0.0 m.nacp >&2; $D/tools/bin/elf2nro m.elf m.nro --icon=$I --nacp=m.nacp >&2; cat m.nro' > "$T/new.nro"
mv "$T/new.nro" out/stardew-mods.nro; ls -l out/stardew-mods.nro
