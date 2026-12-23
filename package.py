from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from hashlib import sha256
import os
os.chdir(Path(__file__).resolve().parent)
name='WastelandFireSupport'
archive=Path('../dist/WastelandFireSupport-v0.2.0-Stable-AE-MO2-KR.zip')
files={'F4SE/Plugins/'+name+'.dll':Path('build/Release/'+name+'.dll'),
 'F4SE/Plugins/'+name+'.ini':Path(name+'.ini'),
 'PrismaUI_F4/views/'+name+'/index.html':Path('index.html')}
archive.parent.mkdir(exist_ok=True)
for item in ['Disclaimer_EN.txt','Disclaimer_KR.txt','BUILD.md','PERMISSIONS.md','THIRD_PARTY.md','CHANGELOG.md','README.md','NOTICE.txt','README_KR.txt','Credits.txt','sdk/PrismaUI-LICENSE.md']:
 files['Docs/'+name+'/'+Path(item).name]=Path(item)
for item in ['Audio.txt']+['sound/'+n+'.wav' for n in ('Request','Received','Coordinates','Approved','ScanPing','ConfirmTone')]:
 files['Sound/FX/'+name+'/'+Path(item).name]=Path(item)
for f in [Path('MCM/Config/WastelandFireSupport')/n for n in ('config.json','settings.ini')]:
 files[f.as_posix()]=f
files.update({'WFS_Support.esp':Path('WFS_Support.esp'),'Seq/WFS_Support.seq':Path('WFS_Support.seq'),
 'Scripts/WFSWorkshopCheck.pex':Path('WFSWorkshopCheck.pex')})
assert all(f.is_file() for f in files.values())
with ZipFile(archive,'w',ZIP_DEFLATED) as z:
 for n,f in files.items():z.write(f,n)
with ZipFile(archive) as z:
 assert z.testzip() is None and len(z.namelist())==len(files)
 for n,f in files.items():
  assert z.read(n)==f.read_bytes()
  if n.endswith('.dll'):print('DLL',sha256(z.read(n)).hexdigest())
print(len(files),'files verified',archive,sha256(archive.read_bytes()).hexdigest())
