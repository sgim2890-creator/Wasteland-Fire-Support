from pathlib import Path
import json,numpy as np
anchors,parts=json.loads(Path(__file__).with_name('model.json').read_text())
verts,faces,*_=parts['WFS_PDA_Screen lit']
tri=np.asarray(verts)[faces]
n=np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])
# Select the front planar triangles by area and proximity to the physical dial.
area=np.linalg.norm(n,axis=1)
candidates=np.flatnonzero(area>.95*area.max())
front=min(candidates,key=lambda i:np.linalg.norm((tri[i].mean(0)-np.array(anchors['WFS_RightDialTarget'])*.07)[1:2]))
glassNormal=n[front]/area[front]
if glassNormal[1]>0:glassNormal=-glassNormal
tap=np.array([3.12,0.,-1.04])
tap[1]=((tri[front,0]-tap)@glassNormal)/glassNormal[1]
assert np.allclose(glassNormal,[0,-1,0]) and abs(tap[1]+1.169)<.001
print('front plane normal',glassNormal,'target',tap)
