"""Extract local bone samples from the already shipped Activate HKX. No authoring."""
from pathlib import Path as P
import json,sys,os,re
import numpy as np
from scipy.spatial.transform import Rotation
root=P(__file__).resolve().parents[1]
sys.path.insert(0,os.path.join(os.environ['WR_NIFLY'],'hkx'))
import anim_fo4 as h
a=h.load_fo4_animation(str(root/'device/private/517/Meshes/Animations/WFS/WFS_Terminal_Activate.hkx'))
assert a.track_to_bone_indices==list(range(94)) and abs(a.duration-2.4)<1e-5
names,parents,*_=json.loads((root/'device/private/poses517.json').read_text())
labels=re.findall('"([^"]+)"',(root/'poses514.inc').read_text().splitlines()[0])+['LArm_Collarbone','RArm_Collarbone']
ids=[names.index(label) for label in labels]
assert len(ids)==42 and ids[:10]==[15,16,17,18,19,21,22,23,24,26]
assert set(ids)=={i for i,n in enumerate(names) if n.startswith(('LArm_','RArm_')) and (i<27 or 'Finger' in n)}
q=np.array([a.tracks[i].rotations for i in ids]).transpose(1,0,2)
p=np.array([a.tracks[i].translations for i in ids]).transpose(1,0,2)
assert q.shape==(73,42,4) and np.isfinite(q).all() and np.isfinite(p).all()
def vec(x):return '{'+','.join('%.9ff'%v for v in x)+'}'
def local(r,v):
 return '{'+','.join(vec(x)+',0' for x in Rotation.from_quat(r).as_matrix().T)+','+vec(v)+',1}'
out='inline static constexpr N clip520[73][42]={\n'
for i in range(73):
 out+='{'+',\n'.join(local(q[i,j],p[i,j]) for j in range(42))+'},\n'
(root/'clip520.inc').write_text(out+'};\n')
print('PASS original Activate HKX 73x42',ids)

