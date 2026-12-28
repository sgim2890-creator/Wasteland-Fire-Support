"""Read-only verification of addresses used by this build against installed AE files."""
import pathlib, re, struct
root=pathlib.Path(__file__).resolve().parent
import sys
exe=pathlib.Path(sys.argv[1]).read_bytes()
db=pathlib.Path(sys.argv[2]).read_bytes()
ids=dict(struct.iter_unpack('<QQ',db[8:]))
assert struct.unpack_from('<Q',db)[0]==len(ids)
pe=struct.unpack_from('<I',exe,60)[0]
machine,count=struct.unpack_from('<HH',exe,pe+4)
assert machine==0x8664
sections=[]
for i in range(count):
 h=pe+24+struct.unpack_from('<H',exe,pe+20)[0]+40*i
 name,size,start=struct.unpack_from('<8sII',exe,h)
 sections.append((name.rstrip(b'\0').decode(),start,start+size,struct.unpack_from('<I',exe,h+36)[0]))
src=(root/'engine.h').read_text(encoding='utf8')
pairs={int(i):int(v,16) for i,v in re.findall(r'\{(\d{7}),(0x[\da-f]+)\}',src)}
assert len(pairs)==44
calls=set(int(x,16) for x in re.findall(r'call<[^>]+>\((0x[0-9a-f]+)',src+''.join((root/f).read_text(encoding='utf8') for f in ['visual519.inc','inventory509.h','terminal.h','gesture.h','rocket.h','plugin.cpp','gunship.h','cinematic.h','reinforcement.h','weapon.h','pose41.inc','range41.h','contacts41.h'])))
calls.update([0x16c8570,0x1a80320,0x9893f0,0x167c1e0,0x10223d0]) # FreeCameraState Update virtual target
assert calls<=set(pairs.values())
for i,rva in pairs.items():
 assert ids[i]==rva,(i,rva,ids[i])
 name,_,_,flags=next(s for s in sections if s[1]<=rva<s[2])
 assert bool(flags&0x20000000)==(rva in calls),(i,name)
 print(f'{i} 0x{rva:08X} {name}')
print(f'PASS {len(pairs)} pairs, {len(calls)} function RVAs')

