# compara a lista do cartão com as pastas de origem no Mac: tudo que vai ser apagado é nosso?
import os
T=(('/switch/SVPC-NX','out/sdcard/switch/SVPC-NX'),('/mono','out/sdcard/mono'),('/switch/smapi-nx/profiles/outros','sampi/perfis/outros'))
ref={}
for top,src in T:
    if not os.path.isdir(src): print('sem referencia',src); continue
    for r,_,fs in os.walk(src):
        for f in fs: ref[(top+'/'+os.path.relpath(os.path.join(r,f),src)).lower()]=os.path.getsize(os.path.join(r,f))
tot={}
for l in open('trabalho/limpeza/cartao.txt',errors='replace'):
    a,_,p=l.rstrip('\n').partition('\t')
    if not a.isdigit(): continue
    top=next(t for t in ('/switch/SVPC-NX','/mono','/switch/smapi-nx/profiles') if p.startswith(t)); x=tot.setdefault(top,[0,0,[],[]]); x[0]+=1; x[1]+=int(a); k=p.lower()
    if k not in ref: x[2].append((p,int(a)))
    elif ref[k]!=int(a): x[3].append((p,int(a)))
for t,x in tot.items():
    print('##',t,x[0],'arquivos',x[1]//2**20,'MB | fora da referencia',len(x[2]),'| tamanho diferente',len(x[3]))
    for q in x[2][:24]: print('   novo',*q)
    for q in x[3][:8]: print('   dif',*q)
