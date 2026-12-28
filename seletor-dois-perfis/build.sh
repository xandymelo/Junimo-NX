#!/bin/bash
# Builds out/stardew-perfis.nro with the sampi Colima profile (start it first). The VM only sees the sampi folder, so the source is copied there.
set -e; cd "$(dirname "$0")"; W=../sampi/try/seletor; mkdir -p out "$W"; cp source/*.[ch] ../sampi/kit/icon.jpg "$W/"
docker --context colima-sampi run --rm --network none --platform linux/amd64 -v "$(cd ../sampi && pwd):/w:ro" sampi-turbo bash -ec '
D=/opt/devkitpro; P=$D/portlibs/switch; A="-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE"; T=$D/tools/bin; mkdir /b; cd /b
$D/devkitA64/bin/aarch64-none-elf-gcc -O2 -Wall -Wextra $A -D__SWITCH__ -I$D/libnx/include -I$P/include -I$P/include/freetype2 -specs=$D/libnx/switch.specs /w/try/seletor/*.c -o p.elf -L$P/lib -L$D/libnx/lib -Wl,--start-group -lfreetype -lharfbuzz -lpng -lbz2 -lz -lnx -lstdc++ -lm -Wl,--end-group >&2
$T/nacptool --create "Stardew - Perfis" "SAMPI-NX" 1.0.0 p.nacp >&2; $T/elf2nro p.elf p.nro --icon=/w/try/seletor/icon.jpg --nacp=p.nacp >&2; cat p.nro' > out/new.nro
mv out/new.nro out/stardew-perfis.nro; ls -l out/stardew-perfis.nro
