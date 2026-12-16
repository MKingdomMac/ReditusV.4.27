"""Deep Heremus wrecks. Blender 5.2. Side atlas XY is the modelling grid.
The second page starts at U=1. All three models share a single material.

Run blender -b --factory-startup --python Wrecks.py to export the FBXs.
Append -- --proof for the render too, or -- --proof-only to keep existing exports.
"""
import bpy, math, sys
from pathlib import Path
from mathutils import Vector
from math import sin, cos, pi
import numpy as np
out=Path(__file__).resolve().parent
if not bpy.app.background:
 raise RuntimeError("Run this generator in background mode to preserve the open Blender scene.")
proof_only='--proof-only' in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True)
def mix(t,a,b):return a+(b-a)*t
def arc(x,y,r,a=0,b=180,n=12):
 return [(x+r*cos(math.radians(i)),y-r*sin(math.radians(i))) for i in np.linspace(a,b,n+1)]
def ramp(t,p):return np.interp(t,*zip(*p))
dark=(497,174,539,196)
gilt=(381,218,440,225)
rubber=(1168,946,1194,988)
oxide=(938,784,948,836)
red=(398,240,421,278)
metal=(264,485,289,492)
def start(short,pivot,floor,scale):
 global name,origin,base,k,faces,verts,uvs,parts
 name='SM_DH_'+short;origin=pivot;base=floor;k=scale*.01
 verts=[];faces=[];uvs=[];parts=[]
def face(pts,uv,page=0,reverse=False):
 if reverse:pts=pts[::-1];uv=uv[::-1]
 if len(pts)==4 and (Vector(pts[0])-Vector(pts[1])).length<.0001:
  pts=pts[1:];uv=uv[1:]
 if len(set(tuple(x) for x in pts))<3:return
 faces.append(list(range(len(verts),len(verts)+len(pts))))
 verts.extend([((x-origin)*k,z*k,(base-y)*k) for x,y,z in pts])
 uvs.extend([(page+u/1536,1-v/1024) for u,v in uv])
def square(a,tx=dark,page=0,rev=False):
 u,v,X,Y=tx
 face(a,[(u,v),(X,v),(X,Y),(u,Y)],page,rev)
def prism(x1,y1,x2,y2,z1,z2,side=dark,top=None,end=dark,page=0,topPage=0):
 def layer(z):return [(x1,y1,z),(x2,y1,z),(x2,y2,z),(x1,y2,z)]
 a=layer(z1);b=layer(z2)
 square(a,side,page);square(b,side,page,True)
 square([a[0],a[1],b[1],b[0]],top or side,topPage,True)
 square([a[2],a[3],b[3],b[2]])
 square([a[0],b[0],b[3],a[3]],end,0,True)
 square([b[1],a[1],a[2],b[2]],end,0,True)
def body(roof,front,back,bottom,profile,tx,fx,bx,crown=10):
 # Front and back both run from eaves to sill. Bottom runs tail to nose.
 contour=roof+back[1:]+bottom+front[:0:-1]
 for sign in (-1,1):
  face([(x,y,sign*profile(x,y)) for x,y in contour],contour,0,sign>0)
 cuts=[-1,-.92,-.68,0,.68,.92,1]
 def point(pt,s,h):
  x,y=pt
  return (x,y-crown*h*(1-abs(s)**4),s*profile(x,y))
 for curve,kind in [(roof,'top'),(front,'face'),(back,'tail')]:
  def ref(i,s):
   x,y=curve[i]
   return point(curve[i],s,1 if kind=='top' or i==0 else 0)
  for i in range(len(curve)-1):
   for l,r in zip(cuts,cuts[1:]):
    vs=[ref(j,t) for j,t in [(i,l),(i+1,l),(i+1,r),(i,r)]]
    if kind=='top' and name.endswith('Wayfarer') and curve[i][0]==411:
     face(vs,[(1281+z,417+(y-429)*1.4) for x,y,z in vs],0,True)
    elif kind=='top' and name.endswith('SundownCoach') and curve[i][0]==214:
     face(vs,[(1304+z,108+(y-106)*.98) for x,y,z in vs],0,True)
    elif kind=='top':face(vs,[tx(x,y,z) for x,y,z in vs],1,True)
    elif kind=='face':face(vs,[fx(x,y,z) for x,y,z in vs],0)
    else:face(vs,[bx(x,y,z) for x,y,z in vs],1,True)
 floor=[back[-1]]+bottom+[front[-1]]
 for a,b in zip(floor,floor[1:]):
  square([(x,y,s*profile(x,y)) for (x,y),s in [(a,1),(b,1),(b,-1),(a,-1)]])
def wheel(x,y,r,w,z,src,angle=0):
 tx,ty,rad=src
 for s in (-1,1):
  def ring(r,d):
   return [(x+u*cos(angle)-s*(d-z)*sin(angle),y+v,d*s+(u*sin(angle))) for u,v in arc(0,0,r,0,-360,22)[:-1]]
  for R,d,scale in [(r,z+w*.5,.97),(r,z-w*.5,.97),(r*.26,z+w*.5+6,.26)]:
   a=ring(R,d)
   coords=arc(tx,ty,rad*scale,0,-360,22)[:-1]
   face(a,coords,0,(d>z)==(s>0))
  for r0,d0,r1,d1,border in [(r,z-w*.5,r,z+w*.5,rubber),(r*.29,z+w*.5,r*.26,z+w*.5+6,gilt)]:
   a=ring(r0,d0);b=ring(r1,d1)
   for i in range(len(a)):square([a[i-1],a[i],b[i],b[i-1]],border,0,s>0)
def fender(x,y,r0,r1,inner,outer,l=5,h=175):
 for side in [-1,1]:
  def ring(r,z):return [(u,v,z*side) for u,v in arc(x,y,r,l,h,16)]
  a=ring(r0,outer);b=ring(r1,outer);c=ring(r1,inner);d=ring(r0,inner)
  for i in range(1,len(a)):
   g=[a[i-1],b[i-1],b[i],a[i]]
   face(g,[(u,v) for u,v,z in g],0,side<0)
   u,v,X,Y={314:(279,504,315,513),329:(293,868,346,877),279:(260,229,298,243),925:(908,238,944,248),677:(646,868,681,876),829:(810,868,850,876)}[x]
   square([b[i-1],b[i],c[i],c[i-1]],(mix((i-1)/16,u,X),v,mix(i/16,u,X),Y),0,side>0)
   square([a[i-1],a[i],d[i],d[i-1]],dark,0,side<0)
  for i in (0,-1):square([a[i],b[i],c[i],d[i]],gilt)
def draw(sidePoly,z0,z1,tip=dark):
 for z in (z0,z1):face([(x,y,z) for x,y in sidePoly],sidePoly,0,z==z1)
 for i in range(len(sidePoly)):
  a,b=sidePoly[i-1],sidePoly[i]
  square([(*a,z0),(*b,z0),(*b,z1),(*a,z1)],tip)
def barrel(cx,cy,z,r,h,rect,top=True,n=14):
 # Short cylindrical trim. Project an end disk from the sheet.
 u,v,X,Y=rect
 ring=[(cx+dx,cy,z+dz)for dx,dz in arc(0,0,r,0,360,n)[:-1]]
 face(ring,arc((u+X)/2,(Y+v)/2,(X-u)/2,0,360,n)[:-1],int(top))
 for i in range(n):
  a,b=ring[i-1],ring[i]
  square([a,b,(b[0],cy+h,b[2]),(a[0],cy+h,a[2])],(684,689,706,704))
def headlight(x,y,z,tx,ty,rad):
 disk=[(x,y+dy,z+dz)for dz,dy in arc(0,0,rad,0,360,12)[:-1]]
 face(disk,arc(tx,ty,rad,0,360,12)[:-1],0)
 for i in range(12):
  a,b=disk[i-1],disk[i]
  square([a,b,(x+15,b[1],b[2]),(x+15,a[1],a[2])],gilt)
def export():
 m=bpy.data.meshes.new(name)
 m.from_pydata(verts,[],faces);m.update()
 ob=bpy.data.objects.new(name,m);bpy.context.collection.objects.link(ob)
 mv=m.uv_layers.new(name='Artwork')
 for l in m.loops:mv.data[l.index].uv=uvs[l.vertex_index]
 bpy.ops.object.select_all(action='DESELECT');ob.select_set(True)
 bpy.context.view_layer.objects.active=ob
 bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT')
 bpy.ops.mesh.remove_doubles(threshold=.00005)
 bpy.ops.mesh.quads_convert_to_tris(quad_method='BEAUTY',ngon_method='BEAUTY')
 bpy.ops.mesh.normals_make_consistent(inside=False)
 bpy.ops.object.mode_set(mode='OBJECT')
 if not proof_only:
  bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False)
 print(name,len(m.polygons),list(ob.dimensions))
 return ob

# Blue cab. An arched fabric top, separated running boards and dropped door.
start('Wayfarer',576,644,.51)
def taxi(x,y):
 return ramp(x,[(235,70),(322,81),(448,98),(740,109),(860,96),(920,63)])*ramp(y,[(389,.77),(421,.92),(491,1),(615,.99)])
body([(247,529),(293,504),(350,494),(411,482),(447,437),(475,416),(528,397),(575,391),(688,391),(751,401),(801,431),(858,492),(891,521),(910,555)],
 [(247,529),(247,544),(246,592),(252,604)],[(910,555),(917,579),(914,597)],
 [(888,597)]+arc(825,581,67,-11,180)+[(745,604),(395,604)]+arc(314,584,72,-12,176)+[(244,594)],
 taxi,lambda x,y,z:(ramp(x,[(247,249),(411,412),(447,517),(528,556),(751,728),(858,782),(910,869)]),507+z*.85),
 lambda x,y,z:(1282+z,524+(y-529)*.83),lambda x,y,z:(1300-z,497+(y-555)*1.62),8)
# Windscreen in its own plane at the front of the hood.
def windscreen(x0,y0,x1,y1,w0,w1,sample):
 u,v,X,Y=sample
 face([(x0,y0,-w0),(x0,y0,w0),(x1,y1,w1),(x1,y1,-w1)],[(u,v),(X,v),(X,Y),(u,Y)])

wheel(314,584,68,37,106,(314,584,65),-.12)
wheel(825,581,66,39,106,(314,584,65))
fender(314,584,73,86,60,132,7,149)
for sign in (-1,1):
 prism(384,597,696,613,sign*91,sign*129,(405,598,478,610),gilt)
 door=[(502,515,107),(560,538,168),(547,642,168),(489,616,108)]
 for d in (0,7):face([(x,y,sign*(z+d)) for x,y,z in door],[(x,y) for x,y,z in door])
 for j in range(4):
  square([(x,y,sign*(z+d)) for (x,y,z),d in [(door[j-1],0),(door[j],0),(door[j],7),(door[j-1],7)]],gilt)
draw([(312,441),(319,435),(324,426),(336,426),(347,441),(347,475),(334,482),(334,503),(325,503),(325,481),(313,474)],-14,14,(1272,460,1292,506))
prism(231,538,250,588,-63,63,(260,499,289,536),metal,(1224,508,1334,569))
car=export()
# Copper reservoir. Bowed cylinder, integrated steel hoops, oval end plates.
start('CopperBowser',566,1003,.605)
def truck(x,y):return ramp(x,[(210,54),(313,72),(339,96),(460,102)])
body([(214,825),(229,812),(313,812),(324,806),(324,738),(454,738)],[(214,825),(214,903),(214,940)],[(454,738),(454,905),(452,928)],
 [(412,928)]+arc(329,950,74,10,161)+[(238,924)],
 truck,lambda x,y,z:(ramp(x,[(214,174),(313,269),(324,309),(454,427)]),828+z),lambda x,y,z:(1280+z,825+(y-825)),lambda x,y,z:(1290+z,738+(y-738)),4)
# Face of the driving compartment.
windscreen(318,738,316,809,93,93,(1204,741,1359,812))
prism(313,727,462,744,-108,108,(318,728,456,742),(304,750,425,921),(1206,726,1357,743),0,1)
prism(206,919,247,947,-103,103,(207,922,243,943),gilt,(1199,919,1362,949))
prism(401,911,923,946,-89,89,(406,920,905,944),dark,(1217,913,1375,942))
prism(420,938,617,956,-79,79,(432,941,574,952))
for sign in (-1,1):
 prism(401,908,602,925,sign*89,sign*121,(414,913,588,922),gilt)
 prism(601,862,879,881,sign*81,sign*142,(619,863,861,881),(848,865,870,879))
wheel(329,950,65,43,112,(329,950,65))
wheel(677,950,65,43,112,(677,950,65))
wheel(829,950,65,43,112,(829,950,65))
fender(329,950,73,88,57,141,0,157)
fender(677,950,73,86,76,142,58,157)
fender(829,950,73,86,76,142,23,115)
rings=[(462,54),(473,77),(493,96),(515,104),(584,104),(591,109),(618,109),(624,104),(816,104),(822,109),(852,109),(857,104),(905,104),(927,96),(946,76),(957,47)]
def tankring(x,r):
 return [(x,805-r*cos(t),1.09*r*sin(t)) for t in np.linspace(-pi,pi,25)]
for i,(x,r) in enumerate(rings):
 b=tankring(x,r)
 if i==0:face(b[:-1],[(1310-z*.82,810+(y-805)*.90) for x,y,z in b[:-1]],1)
 else:
  for j in range(24):
   pts=[a[j],b[j],b[j+1],a[j+1]]
   if 9<=j<15:
    face(pts,[(ramp(u,[(462,447),(591,580),(624,612),(822,835),(857,863),(957,970)]),820+z) for u,v,z in pts],1)
   elif j in (0,1,22,23):square(pts,(784,838,806,856))
   else:face(pts,[(min(953,max(468,u)),min(882,max(700,v))) for u,v,z in pts])
 a=b
# A shallow circular rear face carries the painted corroded cap and hand wheel.
disc=arc(1296,816,111,0,360,24)[:-1]
face([(959,805+(v-816)*.73,(1296-u)*.80) for u,v in disc],disc,1)
for j in range(24):
 def edge(j):
  u,v=disc[j];return (959,805+(v-816)*.73,(1296-u)*.80)
 square([edge(j-1),edge(j),(940,edge(j)[1],edge(j)[2]),(940,edge(j-1)[1],edge(j-1)[2])],oxide)
draw([(438,729),(438,687),(447,666),(471,649),(491,661),(489,672),(465,686),(459,698),(459,729)],46,70,(1269,661,1291,718))
barrel(720,675,0,40,38,(667,770,765,867))
barrel(720,669,0,33,6,(677,778,753,854))
for s in (-1,1):headlight(202,863,49*s,1214,859,12)
for sign in [-1,1]:
 draw(arc(545,852,27,0,360,16)[:-1],sign*96,sign*129,(543,836,558,851))
bowser=export()

# The coach. Keep the sunburst, torn clerestory and arched panes on the paint layer.
start('SundownCoach',591,361,.694)
def coach(x,y):return ramp(x,[(91,62),(204,68),(229,91),(330,113),(1056,113),(1090,94)])*ramp(y,[(46,.82),(107,1)])
body([(125,227),(146,207),(214,196),(237,117),(234,96),(272,68),(342,55),(355,55),(371,72),(545,81),(749,72),(1027,65),(1060,79),(1080,109)],
 [(125,227),(123,312),(125,329)],[(1080,109),(1081,205),(1088,294),(1089,321)],
 [(1000,321)]+arc(925,309,68,-7,188)+[(847,333),(352,333)]+arc(279,309,68,-10,192)+[(206,328)],
 coach,lambda x,y,z:(ramp(x,[(125,126),(214,228),(272,276),(372,371),(1027,1014),(1080,1064)]),196+z),
 lambda x,y,z:(1305+z,221+(y-227)*.95),lambda x,y,z:(1300-z,105+(y-109)),12)

prism(96,305,148,330,-105,105,(92,304,144,328),gilt,(1191,298,1417,328))
prism(112,220,164,302,-68,68,(168,218,186,289),gilt,(1251,215,1356,304))
for s in (-1,1):headlight(107,250,s*62,1237,248,12)
for s in (-1,1):
 prism(347,321,850,336,95*s,133*s,(380,322,824,334),gilt)
 # Luggage rail. The sheet paints the brass beads on the continuous tubing.
 prism(757,51,1031,63,77*s,85*s,(777,52,1026,61),gilt,gilt)
 prism(786,20,1033,28,77*s,85*s,(812,20,1027,27),gilt,gilt)
 for x in (789,842,897,945,993,1029):
  prism(x-4,21,x+4,70,s*77,s*85,(x-3,20,x+3,56),gilt,gilt)
 prism(363,27,570,35,s*74,s*83,(369,28,567,34),red,gilt)
 for x in (370,427,477,527):prism(x-5,32,x+5,80,75*s,83*s,(423,35,434,79),gilt,gilt)
 # Bent bracket and carriage lamp.
 draw([(131,87),(141,67),(166,62),(184,69),(213,96),(229,106),(220,115),(175,80),(158,78),(146,89)],s*82,s*91,gilt)
 draw([(127,116),(137,105),(145,85),(151,106),(166,115),(163,155),(148,169),(130,154)],s*75,s*98,(1165,129,1184,164))
 prism(200,106,211,200,82*s,91*s,(202,112,210,190),gilt,gilt)
draw([(623,59),(636,22),(670,16),(752,41),(738,78),(674,77)],-54,28,(671,35,716,66))
prism(634,20,686,28,-52,26,(643,22,681,29),(648,51,680,73),gilt)
wheel(279,309,62,39,109,(279,309,62))
wheel(925,309,62,39,109,(925,309,62))
fender(279,309,70,89,60,135,0,171)
fender(925,309,70,81,81,135,0,180)
coachcar=export()

# Optional Blender proof of the exported UVs from the game camera.
if proof_only or '--proof' in sys.argv:
 from mathutils import Euler
 sc=bpy.context.scene
 sc.render.engine='CYCLES';sc.cycles.samples=5
 sc.cycles.max_bounces=1;sc.cycles.use_denoising=True
 sc.world=bpy.data.worlds.new('Sky');sc.world.color=(.30,.31,.37)
 sc.view_settings.view_transform='Standard'
 cam=bpy.data.cameras.new("Survey")
 camera=bpy.data.objects.new("Camera",cam);sc.collection.objects.link(camera);sc.camera=camera
 camera.location=(-6,-15,9.0);camera.rotation_euler=(Vector((0,0,.4))-camera.location).to_track_quat('-Z','Y').to_euler()
 cam.type='ORTHO';cam.ortho_scale=13.8
 sc.render.resolution_x=1480;sc.render.resolution_y=935
 for ob,x,y,a in [(coachcar,-1.66,1.8,.13),(car,-2.39,-3.79,-.10),(bowser,2.66,-2.56,-.04)]:
  ob.location=(x,y,0);ob.rotation_euler[2]=a
 for tex in ['T_DH_Wrecks','T_DH_Roofs']:
  mat=bpy.data.materials.new(tex);mat.use_nodes=True
  for ob in [coachcar,car,bowser]:ob.data.materials.append(mat)
  nn=mat.node_tree.nodes;link=mat.node_tree.links.new
  def node(n):return nn.new('ShaderNode'+n)
  def op(code,a,b):
   m=node('Math');m.operation=code
   link(a,m.inputs[0])
   if isinstance(b,float):m.inputs[1].default_value=b
   else:link(b,m.inputs[1])
   return m.outputs[0]
  t=node('TexImage');t.image=bpy.data.images.load(str(out/(tex+'.png')));t.interpolation='Closest'
  sep=node('SeparateColor');link(t.outputs[0],sep.inputs[0])
  mask=op('GREATER_THAN',sep.outputs[1],op('ADD',op('MULTIPLY',sep.outputs[0],1.16),.035))
  mixnode=node('MixRGB');link(mask,mixnode.inputs[0]);link(t.outputs[0],mixnode.inputs[1]);mixnode.inputs[2].default_value=(.012,.007,.013,1)
  p=nn.get('Principled BSDF')
  link(mixnode.outputs[0],p.inputs['Base Color'])
  link(mixnode.outputs[0],p.inputs['Emission Color'])
  p.inputs['Emission Strength'].default_value=.26
  p.inputs['Roughness'].default_value=.85
  p.inputs['Specular IOR Level'].default_value=.1
 for ob in (coachcar,car,bowser):
  m=ob.data
  for f in m.polygons:f.material_index=int(m.uv_layers[0].data[f.loop_start].uv.x>=1)
 bpy.ops.mesh.primitive_plane_add(size=160,location=(0,0,0))
 floor=bpy.context.object
 floor.data.materials.append(bpy.data.materials.new("Flint"))
 floor.data.materials[0].use_nodes=True
 floor.data.materials[0].node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.141,.105,.122,1)
 bpy.ops.object.light_add(type='SUN',location=(-5,2,6))
 sun=bpy.context.object;sun.data.energy=2.95;sun.data.angle=.14;sun.rotation_euler=(.44,-.55,-.25)
 sc.render.filepath=str(out/'WrecksPreview.png');bpy.ops.render.render(write_still=True)

