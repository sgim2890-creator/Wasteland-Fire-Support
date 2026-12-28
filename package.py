"""Rebuild the MO2 archive with verified media from the official installation."""
from pathlib import Path
import argparse, hashlib, json, shutil, subprocess, sys, zipfile, uuid
s=Path(__file__).resolve().parent
p=argparse.ArgumentParser()
for k in ('assets','dll','out'): p.add_argument('--'+k,type=Path,required=True)
a=p.parse_args()
out=a.out.resolve()
work=out/('assembly-'+uuid.uuid4().hex)
work.mkdir(parents=True)
def digest(b): return hashlib.sha256(b).hexdigest()
files={}
for name,h in json.loads((s/'assets.json').read_text()).items():
    data=(a.assets/name).read_bytes()
    if digest(data)!=h: raise ValueError(name)
    files[name]=data
for f in s.glob('*.py'): shutil.copy2(f,work)
shutil.copy2(s/'channel_ids.h',work)
shutil.copytree(s/'MCM',work/'MCM')
for script in ['bridge','prop507','free519','verify_bridge','verify_prop507','verify_free519','verify_world','verify_rocket']:
    subprocess.run([sys.executable,'-X','utf8',script+'.py'],cwd=work,check=True)
for ext,folder,count in [('esp','',3),('pex','Scripts/',6),('seq','Seq/',3)]:
    generated=list(work.glob('*.'+ext))
    if len(generated)!=count: raise ValueError(ext)
    for f in generated: files[folder+f.name]=f.read_bytes()
for f in (s/'MCM').rglob('*'):
    if f.is_file() and f.name in ('config.json','settings.ini'): files[f.relative_to(s).as_posix()]=f.read_bytes()
for name in ['WFS_Foley.ini','WFS_Motion.ini','WastelandFireSupport.ini']:
    files['F4SE/Plugins/'+name]=(s/name).read_bytes()
files['F4SE/Plugins/WastelandFireSupport.dll']=a.dll.read_bytes()
files['Sound/FX/WastelandFireSupport/Audio.txt']=(s/'Audio.txt').read_bytes()
for name in 'index.html terminal.html support.html adjust.js film.js gunhud.js terminal.js'.split():
    files['PrismaUI_F4/views/WastelandFireSupport/'+name]=(s/name).read_bytes()
if len(files)!=372 or len(set(map(str.lower,files)))!=372: raise ValueError('Unexpected file set')
z=out/'Wasteland-Fire-Support-v5.0.1.zip'
with zipfile.ZipFile(z,'w') as archive:
    for name,data in sorted(files.items()):
        archive.writestr(zipfile.ZipInfo(name,(2026,1,1,0,0,0)),data,zipfile.ZIP_DEFLATED,9)
with zipfile.ZipFile(z) as archive:
    if archive.testzip(): raise ValueError('CRC')
    archive.extractall(work/'check')
for name,data in files.items():
    if (work/'check'/name).read_bytes()!=data: raise ValueError(name)
(out/'SHA256SUMS.txt').write_bytes((digest(z.read_bytes())+'  '+z.name+'\n').encode())
print('Verified',len(files),'files,',z.stat().st_size,'bytes',digest(z.read_bytes()))
