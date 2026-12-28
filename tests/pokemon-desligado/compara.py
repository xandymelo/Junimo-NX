import sys,zlib,re,html,json
def rd(p): b=open(p,'rb').read(); return (b if b.lstrip(b'\xef\xbb\xbf')[:1]==b'<' else zlib.decompress(b)).decode('utf8')
K=r'<key><string>smapi/mod-data/griff\.pelippertown/pokemon-companion</string></key><value><string>(.*?)</string>'
R=[]
for n,p in zip(('original','sem o mod','religado'),sys.argv[1:]):
    t=rd(p); m=re.search(K,t,re.S|re.I); j=html.unescape(m[1]) if m else ''; d=json.loads(j) if j else {}
    r=dict(dia=int(re.search(r'<dayOfMonth>(\d+)',t)[1]),json=j,comp=d.get('Companions'),caught=d.get('CaughtSpecies'),itens=sorted(re.findall(r'<itemId>(Griff\.PelipperTown_\w+)',t)),chaves=set(re.findall(r'<string>(Griff\.PelipperTown/[^<]+)',t))); R.append(r)
    c=r['comp'] or []; c=list(c.values()) if isinstance(c,dict) else c
    print('##',n,'dia',r['dia'],'| Pokémon',[(x.get('SpeciesId') or x.get('Species') or x.get('Id'),x.get('Level')) for x in c],'| capturados',len(r['caught'] or []),'| itens',r['itens'],'| marcas no mapa',len(r['chaves']))
o,s,c=R; bad=0
def ck(ok,n):
    global bad; bad+=not ok; print('PASS' if ok else 'FAIL',n)
ck(s['dia']==o['dia']+1 and c['dia']==s['dia']+1,'given the farm, when sleeping without and then with the mod, then both nights are saved')
ck(o['json']==s['json'],'given the mod is off, when the night is saved, then the Pokemon data stays exactly the same')
ck(o['itens']==s['itens'],'given the mod is off, when the night is saved, then its items stay')
ck(o['chaves']<=s['chaves'],'given the mod is off, when the night is saved, then its marks on the map stay')
ids=lambda r:sorted(str(x.get('Id') or x.get('SpeciesId')) for x in (r['comp'].values() if isinstance(r['comp'],dict) else r['comp'] or []))
ck(ids(o)==ids(c) and o['caught']==c['caught'] and o['itens']==c['itens'],'given the mod is on again, when the next night is saved, then the same Pokemon and items are there')
sys.exit(bad>0)
