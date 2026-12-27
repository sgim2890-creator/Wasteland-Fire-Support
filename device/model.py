import bpy as b, math as m, os,json
from pathlib import Path
from mathutils import Vector
os.chdir(Path(__file__).parent)
b.ops.wm.read_factory_settings(use_empty=True)
sc=b.context.scene;sc.unit_settings.scale_length=.001
def node(n,p,parent=None):
 o=b.data.objects.new(n,None);sc.collection.objects.link(o);o.location=p;o.parent=parent;o.empty_display_size=3;return o
root=node('WFS_PDA_Root',(0,0,0))
anchors={'WFS_LeftGrip':(-119,0,0),'WFS_RightDialTarget':(93,-25,39),'WFS_SwipeStart':(54,-17,0),'WFS_SwipeEnd':(-53,-17,0)}
for k,p in anchors.items():node(k,p,root)
dial=node('WFS_PDA_Dial',(93,-15,39),root)
atlas=b.data.images.load(str(Path('preview.png').absolute()));atlas.pack();atlas.filepath='//preview.png'
mats=[]
for i in range(9):
 mat=b.data.materials.new('Field_'+str(i));mat.use_nodes=True;nt=mat.node_tree
 tex=nt.nodes.new("ShaderNodeTexImage");tex.image=atlas
 bs=nt.nodes['Principled BSDF'];nt.links.new(tex.outputs[0],bs.inputs['Base Color'])
 bs.inputs['Roughness'].default_value=.34 if i==2 else .58
 bs.inputs['Metallic'].default_value=.78 if i==2 else .15
 if i in (3,4,5):
  nt.links.new(tex.outputs[0],bs.inputs['Emission Color']);bs.inputs['Emission Strength'].default_value=1.2
 mats.append(mat)
parts={}
def add(name,c,p,d,r=0,cyl=False,rot=0,parent=root):
 if cyl:b.ops.mesh.primitive_cylinder_add(vertices=32,radius=d[0],depth=d[1],rotation=(m.pi/2,0,0))
 else:b.ops.mesh.primitive_cube_add()
 o=b.context.object;o.name='WFS_PDA_'+name
 if not cyl:o.dimensions=d
 b.ops.object.transform_apply(location=False,rotation=True,scale=True)
 if r:
  mod=o.modifiers.new('Milled edges','BEVEL');mod.width=r;mod.segments=3 if r>1 else 1
  b.ops.object.modifier_apply(modifier=mod.name)
 o.parent=parent;o.location=p;o.rotation_euler.y=rot;o.data.materials.append(mats[c])
 mesh=o.data;mesh.calc_loop_triangles();uv=mesh.uv_layers.active.data
 group=name if name in ('Body','LED','Screen','Buttons','Antenna') or parent==dial else ('Metal' if c==2 else 'Trim')
 key='WFS_PDA_'+group+' '+('lit' if c in [3,4,5] else 'case')
 vs,ts,us,ns=parts.setdefault(key,([],[],[],[]))

 mat=__import__('mathutils').Matrix.Translation(Vector(p)) @ __import__('mathutils').Matrix.Rotation(rot,4,'Y')
 for tri in mesh.loop_triangles:
  ts.append([len(vs)+j for j in range(3)])
  for j in tri.loops:
   v=mesh.vertices[mesh.loops[j].vertex_index].co
   w,h=(v.x/d[0]+.5,v.z/d[2]+.5) if not cyl else uv[j].uv[:]
   coord=((680*(c%3)+12+656*w)/2048,1-(680*(c//3)+12+656*(1-h))/2048)
   uv[j].uv=coord;us.append(coord);vs.append(list((mat@v)*.07));ns.append(list(mat.to_3x3()@tri.normal))
add('Body',0,(19,0,0),(197,28,146),7)
add('Gasket',1,(19,1,0),(199,5,147),2)
add('Shield',7,(19,12,0),(185,10,130),4)
for z in (-59,59):add('Bridge',0,(-95,0,z),(65,24,21),5)
add('Handle',1,(-119,0,0),(22,29,119),8)
for z in range(-45,46,9):add('Rib',7,(-119,0,z),(24,30,4),1.8)
for x in (-118,105):
 for z in (-61,61):
  add('Bumper',1,(x,0,z),(30,36,29),6)
  add('Bolt',2,(x,-18,z),(4,2),.5,True)
  add('Slot',1,(x,-19.1,z),(5,1,1),.1,False,.72)
for name,k,y,w,h in [('Frame',7,-14,157,121),('Seal',1,-15,151,115),('Lip',2,-15.6,144,106),('Screen',3,-16.1,141,103)]:
 add(name,k,(-5,y,0),(w,1.2,h),.45)
for i in range(32):
 a=i*m.pi/16
 add('Knurl',1,(13*m.cos(a),-4,13*m.sin(a)),(2,8,1.7),.4,False,-a,dial)
add('Drum',2,(0,-4,0),(13,9),1,True,parent=dial)
add('Cap',1,(0,-9,0),(10,2),.6,True,parent=dial)
add('Index',5,(0,-10,6),(2,1,7),.3,parent=dial)
for i in range(11):
 a=m.radians(20+14*i)
 add('Scale',6,(93+17*m.cos(a),-15,39+17*m.sin(a)),(3,1,.8),.1,False,-a)
for i in range(3):
 add('Buttons',8 if i==2 else 1,(93,-16,9-i*17),(24,7,13),3)
 for j in (-1,1):add('Mark',6,(93+j*3,-19.6,9-i*17),(2,1,4),.3)
 add('LED',4 if i!=2 else 5,(78+i*8,-15,-45),(2.4,2),.5,True)
for i in range(8):add('Vent',1,(-35+i*10,-14.6,-66),(6,2,3),.8)
for z in (-65,65):
 for x in (-76,74):add('Screw',2,(x,-14,z),(2.6,2),.3,True)
add('Antenna',1,(71,1,87),(9,10,35),4)
for z in [75,79,83]:add('Collar',7,(71,1,z),(14,15,3),1)
for i in range(14):add('Fin',7,(-61+11*i,17,0),(5,4,104),1)
Path('model.json').write_text(json.dumps([dict(anchors, WFS_PDA_Dial=list(dial.location)),parts]))
def look(o,p):
 o.location=p;o.rotation_euler=(Vector((0,0,8))-Vector(p)).to_track_quat('-Z','Y').to_euler()
b.ops.object.camera_add();cam=sc.camera=b.context.object;look(cam,(135,-535,168));cam.data.type='ORTHO';cam.data.ortho_scale=319
sc.world=b.data.worlds.new('Studio');sc.world.color=(.095,.116,.13)
for p,e in [((-165,-300,300),2400000),((270,-170,110),900000),((60,200,220),3400000)]:
 b.ops.object.light_add(type='AREA');l=b.context.object;look(l,p);l.data.energy=e;l.data.size=220
sc.render.engine='CYCLES';sc.cycles.samples=8;sc.render.resolution_x=960;sc.render.resolution_y=720
b.context.preferences.filepaths.save_version=0;sc.render.filepath='//Field-05.png';b.ops.wm.save_as_mainfile(filepath=str(Path('Field-05.blend').absolute()))
b.ops.render.render(write_still=True)
