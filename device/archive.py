from pathlib import Path as P
from struct import unpack
import zlib,sys,re,json
def index(file):
 with file.open('rb') as f:
  sig,ver,kind,count,names=unpack('<4sI4sIQ',f.read(24))
  assert sig==b'BTDX' and ver in (1,7,8)
  f.seek(names)
  paths=[f.read(unpack('<H',f.read(2))[0]).decode('cp1252',errors='replace').replace('\\','/').lower() for _ in range(count)]
  f.seek(24)
  for path in paths:
   if kind==b'GNRL':
    offset,sz,raw=unpack('<16xQII4x',f.read(36)); entry=(offset,sz,raw)
   else:
    chunks,h,w,mip,fmt=unpack('<13xB2xHHBB2x',f.read(24)); entry=(w,h,mip,fmt);f.seek(chunks*24,1)
   yield path,entry
def read(file,entry):
 offset,sz,raw=entry
 with file.open('rb') as f:
  f.seek(offset);d=f.read(sz or raw)
 if sz:d=zlib.decompress(d)
 assert len(d)==raw
 return d
