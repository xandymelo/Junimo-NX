#!/usr/bin/env bash
# Builds out/stardew-mods.nro in a container. Uses the image of builder/build.sh (builder/Dockerfile.turbo).
#   native/mod-menu/build.sh [icon.jpg]      environment: DOCKER ("docker"), IMAGE ("smapi-nx-turbo:local")
# The default icon is our own drawing (icon.jpg). Files go through pipes, so no folder is mounted.
set -euo pipefail
ICON=icon.jpg; [ $# = 0 ] || ICON="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
cd "$(dirname "$0")"; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; mkdir -p out
cp source/*.[ch] "$T/"; cp VERSION "$T/"; cp "$ICON" "$T/icon.jpg"
COPYFILE_DISABLE=1 tar -C "$T" -cf - . | ${DOCKER:-docker} run -i --rm --network none --platform linux/amd64 "${IMAGE:-smapi-nx-turbo:local}" bash -ec '
D=/opt/devkitpro; P=$D/portlibs/switch; mkdir /b; cd /b; tar xf - >&2;
$D/devkitA64/bin/aarch64-none-elf-gcc -O2 -Wall -Wextra -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE -D__SWITCH__ -I$D/libnx/include -I$P/include -I$P/include/freetype2 -specs=$D/libnx/switch.specs *.c -o m.elf -L$P/lib -L$D/libnx/lib -Wl,--start-group -lfreetype -lharfbuzz -lpng -lbz2 -lz -lnx -lstdc++ -lm -Wl,--end-group >&2
$D/tools/bin/nacptool --create "Junimo-NX" "xandymelo" "$(cat VERSION)" m.nacp >&2; $D/tools/bin/elf2nro m.elf m.nro --icon=icon.jpg --nacp=m.nacp >&2; cat m.nro' > "$T/new.nro"
mv "$T/new.nro" out/stardew-mods.nro; ls -l out/stardew-mods.nro
