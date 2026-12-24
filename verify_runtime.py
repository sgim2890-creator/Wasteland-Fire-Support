"""Read-only verification of addresses used by this build against installed AE files."""
import argparse, pathlib, re, struct
root=pathlib.Path(__file__).resolve().parent
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('exe',type=pathlib.Path,help='Fallout4.exe')
parser.add_argument('database',type=pathlib.Path,help='version-1-11-240-0.bin')
args=parser.parse_args()
db=args.database.read_bytes()
exe=args.exe.read_bytes()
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
assert len(pairs)==37
calls=set(int(x,16) for x in re.findall(r'call<[^>]+>\((0x[0-9a-f]+)',src+(root/'rocket.h').read_text(encoding='utf8')+(root/'plugin.cpp').read_text(encoding='utf8')))
calls.add(0x10223d0) # FreeCameraState Update virtual target
assert calls<=set(pairs.values())
for i,rva in pairs.items():
 assert ids[i]==rva,(i,rva,ids[i])
 name,_,_,flags=next(s for s in sections if s[1]<=rva<s[2])
 assert bool(flags&0x20000000)==(rva in calls),(i,name)
 print(f'{i} 0x{rva:08X} {name}')
print(f'PASS {len(pairs)} pairs, {len(calls)} function RVAs')
