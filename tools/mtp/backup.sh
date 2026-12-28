#!/bin/bash
# Só lê o cartão: copia as fazendas para o Mac, confere se abrem, traz os registros e lista as pastas que uma gravação toca.
cd "$(dirname "$0")/../.."; T=$PWD/tools/mtp/bin; R=/switch/smapi-nx
pgrep -f dbibackend.py >/dev/null && echo "AVISO: dbi ainda rodando"; ioreg -p IOUSB -l -w0 | grep -q '"USB Product Name" = "DBI"' || { echo "DBI nao conectado"; exit 1; }
D=$(date +%F-%H%M); B=$PWD/backup-saves-modificado-$D; A=$(cat logs-switch/ultimo-backup-perfis 2>/dev/null); mkdir "$B" || exit 1
$T/mtppull 00010001 $R/home/.config/StardewValley "$B/pokemon" 2>&1 | grep -E '^FAIL|ERROR|NOT|no dev'; sleep 1
python3 -I - "$B" <<'PY' || { echo "PAREI: backup com problema"; exit 1; }
import sys,zlib,pathlib,xml.etree.ElementTree as E
ds=sorted(d for d in pathlib.Path(sys.argv[1],'pokemon','Saves').iterdir() if d.is_dir()); assert len(ds)>=5,ds
for d in ds:
    b=(d/d.name).read_bytes(); x=b if b.lstrip(b'\xef\xbb\xbf')[:1]==b'<' else zlib.decompress(b); E.fromstring(x.lstrip(b'\xef\xbb\xbf')); print('PASS save abre:',d.name,len(b))
PY
echo "$B" > logs-switch/ultimo-backup-perfis
for s in "$B"/pokemon/Saves/*/; do n=$(basename "$s"); cmp -s "$s$n" "$A/pokemon/Saves/$n/$n" || echo "MUDOU desde o ultimo backup: $n"; done
mkdir -p logs-switch/$D; ONLY=smapi-nx-boot.txt $T/mtponly 00010001 $R/game logs-switch/$D/boot 2>&1 | grep -E 'ERROR|FAIL'; sleep 1
show() { echo "== $1"; $T/mtpls 00010001 "$1" 2>/dev/null | grep -vE 'Device 0|Android'; sleep 1; }
show $R; show /switch | grep -iE '==|stardew'; show $R/game/Mods; echo "backup: $B"
