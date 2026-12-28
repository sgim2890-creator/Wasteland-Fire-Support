"""Check the supported local Fallout runtime without starting or editing the game."""
from pathlib import Path
import struct,sys
p=Path(sys.argv[1])
with p.open('rb') as f:
 def read(i,n):
  f.seek(i);return f.read(n)
 def num(i,n=4):return int.from_bytes(read(i,n),'little')
 pe=num(60);assert read(pe,4)==b'PE\0\0'
 start=pe+24+num(pe+20,2)
 sections=[struct.unpack('<IIII',read(start+i*40+8,16)) for i in range(num(pe+6,2))]
 def data(rva,n):
  return next(read(off+rva-r,n) for vs,r,size,off in sections if r<=rva and rva+n<=r+size)
 base=num(pe+48,8)
 for addr,sz,expected in [(0xcd31bc,24,0xa55b38d9),(0xc63400,12,0xb7ff5394),(0xcd2cbf,6,0x6eeb7f1a)]:
  h=2166136261
  for byte in data(addr,sz):h=((h^byte)*16777619)&0xffffffff
  assert h==expected,(hex(addr),hex(h))
 print('PASS 1.11.240 hit evidence signatures')
 for slot,handler,locator in [(0x25aab48,0x1021450,0x2a53de0),(0x2522ac8,0x102e050,0x29832d0)]:
  assert int.from_bytes(data(slot,8),'little')-base==handler
  assert int.from_bytes(data(slot-72,8),'little')-base==locator
 print('PASS both game camera button handlers and class locators')

if len(sys.argv)>2:
 import re
 raw=Path(sys.argv[2]).read_bytes()
 code=(Path(__file__).resolve().parent.parent/'engine.h').read_text(encoding='utf8')
 refs={(int(i),int(x,16)) for i,x in re.findall(r'\{(\d+),(0x[0-9A-Fa-f]+)\}',code.split('Addr ids[]=')[1].split('};')[0])}
 assert struct.unpack_from('<Q',raw)[0]*16+8==len(raw)
 missing=refs.difference(struct.iter_unpack('<QQ',raw[8:]))
 assert len(refs)==44 and not missing,missing
 print('PASS 44 WFS addresses match the installed Address Library')
