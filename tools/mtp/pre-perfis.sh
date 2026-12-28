#!/bin/bash
# read only: backs up both profiles' saves to the Mac, checks they open, lists the card folders that a write touches
cd "$(dirname "$0")/../.."; T=$PWD/tools/mtp/bin; R=/switch/smapi-nx; O=$R/profiles/outros
pgrep -f dbibackend.py >/dev/null && echo "AVISO: dbi ainda rodando"; ioreg -p IOUSB -l -w0 | grep -q '"USB Product Name" = "DBI"' || { echo "DBI nao conectado"; exit 1; }
B=$PWD/backup-saves-modificado-$(date +%F-%H%M)-pre-saves; mkdir "$B" || exit 1; $T/mtppull 00010001 $R/home/.config/StardewValley $B/pokemon 2>&1 | grep -E '^FAIL|ERROR|NOT|no dev'; sleep 1; $T/mtppull 00010001 $O/home/.config/StardewValley $B/outros 2>&1 | grep -E '^FAIL|ERROR|NOT|no dev'; echo $B > logs-switch/ultimo-backup-perfis; sleep 1
python3 -I - $B <<'EOF' || { echo "PAREI: backup com problema"; exit 1; }
import sys,zlib,pathlib,xml.etree.ElementTree as E
for p,n in(('pokemon',5),('outros',3)):
    ds=sorted(d for d in pathlib.Path(sys.argv[1],p,'Saves').iterdir() if d.is_dir()); assert len(ds)>=n,ds
    for d in ds:
        b=(d/d.name).read_bytes(); x=b if b.lstrip(b'\xef\xbb\xbf')[:1]==b'<' else zlib.decompress(b); E.fromstring(x.lstrip(b'\xef\xbb\xbf')); print('PASS save abre:',p,d.name,len(b))
EOF
show() { echo "== $1"; $T/mtpls 00010001 "$1" 2>/dev/null | grep -vE 'Device 0|Android'; sleep 1; }
show $R; show /switch | grep -iE '==|stardew'; show $O; show $O/home; show $O/home/smapi-nx-aot; show $O/Mods/PelipperSwitchCompat; show $R/game/Mods/PelipperSwitchCompat
