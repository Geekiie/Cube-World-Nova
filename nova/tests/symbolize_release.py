"""Resolve retained MSVC COFF contributions against an existing release image without relinking."""
from pathlib import Path
from collections import defaultdict
import argparse, struct

def sections(b):
    big=b[:4]==b'\0\0\xff\xff';symwidth=20 if big else 18
    if big:
        nsec,psym,nsym=struct.unpack_from('<III',b,44);start=56
    else:
        _,nsec,_,psym,nsym,opt,_=struct.unpack_from('<HHIIIHH',b);start=20+opt
    strings=psym+nsym*symwidth;syms=defaultdict(list);idx=0
    while idx<nsym:
        pos=psym+idx*symwidth;tag=b[pos:pos+8]
        val,sec,typ,storage,aux=struct.unpack_from('<IiHBB' if big else '<IhHBB',b,pos+8)
        if typ==0x20 and sec>0:
            if tag.startswith(b'\0'*4):
                startname=strings+struct.unpack_from('<I',tag,4)[0];end=b.find(b'\0',startname);tag=b[startname:end]
            syms[sec].append((val,tag.rstrip(b'\0').decode('ascii',errors='replace')))
        idx+=1+aux
    for i in range(nsec):
        p=start+40*i;rawsize,ptr,rel,_,nrel=struct.unpack_from('<IIIIH',b,p+16);c=struct.unpack_from('<I',b,p+36)[0]
        if c&0x20 and ptr and rawsize:yield ptr,rawsize,rel,nrel,sorted(syms.get(i+1,[]))

def lookup(exe,objects,addresses):
    image=exe.read_bytes();pe=struct.unpack_from('<I',image,60)[0];n=struct.unpack_from('<H',image,pe+6)[0];opt=struct.unpack_from('<H',image,pe+20)[0]
    ranges=[]
    for i in range(n):
        pos=pe+24+opt+40*i;vs,rva,size,ptr=struct.unpack_from('<IIII',image,pos+8);ranges.append((rva,vs,ptr))
    candidates=[]
    for addr in addresses:
        raw=next(ptr+addr-rva for rva,vs,ptr in ranges if rva<=addr<rva+vs)
        for shift in (-33,-23,-14,-9,0,4,10,18,28):
            marker=image[raw+shift:raw+shift+8];candidates.append((addr,raw,shift,marker))
    for obj in objects.rglob('*.obj'):
        data=obj.read_bytes();ss=None;seen=set()
        for addr,raw,shift,marker in candidates:
            at=data.find(marker)
            while at>=0:
                if ss is None:ss=list(sections(data))
                for ptr,size,rel,nrel,syms in ss:
                    within=at-shift-ptr
                    if within<0 or within>=size:continue
                    key=addr,ptr,within
                    if key in seen:break
                    seen.add(key)
                    excluded=set()
                    for idx in range(nrel):
                        rr,_,kind=struct.unpack_from('<IIH',data,rel+idx*10)
                        excluded.update(range(rr,rr+4))
                    low=max(0,within-100);hi=min(size,within+100)
                    same=sum(data[ptr+i]==image[raw+i-within] for i in range(low,hi) if i not in excluded);total=sum(i not in excluded for i in range(low,hi))
                    if same!=total or total<14:break
                    near=[(v,s) for v,s in syms if v<=within];sym=near[-1] if near else (0,'unresolved')
                    print(hex(addr),obj.name,sym[1],f'+{within-sym[0]:x}',f'({same}/{total} nonrelocation bytes)',flush=True);break
                at=data.find(marker,at+1)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('objects',type=Path);p.add_argument('addresses',nargs='+',type=lambda x:int(x,0));a=p.parse_args();lookup(a.exe,a.objects,a.addresses)
