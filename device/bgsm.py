import struct,sys,os
from pathlib import Path
sys.path.insert(0,os.environ['WR_NIFLY'])
from pyn.bgsmaterial import MaterialFile
dst=Path('Data/Materials/WFS502');dst.mkdir(exist_ok=True,parents=True)
def generate(name,atlas,strength,smooth,env=0,two=False,light=False):
    data=bytearray()
    def write(fmt,*values):data.extend(struct.pack('<'+fmt,*values))
    def string(value):
        a=value.encode('ascii')+b'\0';write('I',len(a));data.extend(a)
    write('4sII5fBIIB?',b'BGSM',2,3,0,0,1,1,.06 if name=="glass" else 1,int(name=="glass"),6,7,128,False)
    write('10BfBfB',1,name!='glass',0,0,0,two,0,0,0,0,0,env>0,env,0)
    assert len(data)==63,len(data)
    base='WFS502/'+atlas
    for x in ('d','n','s'):string(base+'_'+x+'.dds')
    string('');string('Shared/Cubemaps/mipblur_DefaultOutside1_dielectric.dds' if env else '')
    string(base+'_g.dds' if light else '')
    for _ in range(3):string('')
    write('BBffBf',0,0,2,0,0,.3)
    write('B12f',1,1,1,1,strength,smooth,5,*([-1.]*6))
    string('template/ArmorTemplate_Wet.bgsm')
    write('BB',0,light)
    if light:write('fff',.58,1.,.63)
    write('f12B',1.6 if light else 1,0,0,0,1,0,1,0,0,light,0,0,0)
    write('3f4B6fB',.5,.5,.5,0,0,0,0,0,0,0,0,0,.5,0)
    p=dst/(name+'.bgsm');p.write_bytes(data)
    m=MaterialFile.Open(p)
    assert m.sourcefile.closed and m.specularEnabled and m.castShadows and m.twoSided==two and m.emitEnabled==m.glowmap==light and abs(m.smoothness-smooth)<1e-5 and abs(m.grayscaleToPaletteScale-.5)<1e-5
    print(p.name,len(data),m.textures['Diffuse'],m.glowmap)
