"""Build the Deep Heremus cable handrail in Blender 5.2 background mode.
Trail.json contains landscape samples in centimetres, local to this particular approach.
The three cableway atlas strips and brass hardware match QuickSand/Cableway.py.
"""
import bpy,json,math
from pathlib import Path
from mathutils import Vector
from math import sin,cos,pi,tau
out=Path(__file__).resolve().parent
d=json.loads((out/'Trail.json').read_text())
bpy.ops.wm.read_factory_settings(use_empty=True)
def xyz(p):
 x,y,z=[(a-b)*.01 for a,b in zip(p,d['origin'])]
 return Vector((x,-y,z))
def export(label,verts,faces,uvs):
 tag='SM_DH_Bend'+label
 mesh=bpy.data.meshes.new(tag)
 mesh.from_pydata(verts,[],faces)
 mesh.update()
 uv=mesh.uv_layers.new(name='UVMap')
 assert len(uv.data)==len(uvs)
 for i,p in enumerate(uvs):uv.data[i].uv=p
 o=bpy.data.objects.new(tag,mesh)
 bpy.context.scene.collection.objects.link(o)
 bpy.ops.object.select_all(action='DESELECT')
 o.select_set(True)
 bpy.context.view_layer.objects.active=o
 bpy.context.view_layer.update()
 bpy.ops.export_scene.fbx(filepath=str(out/(tag+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',use_mesh_modifiers=False,mesh_smooth_type='FACE',add_leaf_bones=False)
 print(tag,len(verts),len(faces),[round(x,2) for x in o.dimensions])
v=[];f=[];uv=[]
tiles={'metal':(2,185,64,64),'copper':(70,185,64,64),'base':(138,185,64,64),'spar':(2,2,23,125),'cable':(53,2,12,125),'rope':(2,131,96,50),'dark':(103,166,97,14)}
def face(poly,t,uv0):
 x,y,w,h=tiles[t]
 f.append(list(range(len(v),len(v)+len(poly))))
 v.extend(poly);uv.extend([((x+.5+(w-1)*u)/256,1-(y+.5+(h-1)*r)/256) for u,r in uv0])
def tube(a,b,r,t,n=8,top=None,r2=None):
 axis=(b-a).normalized()
 x=axis.orthogonal().normalized();y=axis.cross(x)
 def point(c,r,j):return c+r*(x*cos(tau*j/n)+y*sin(tau*j/n))
 for k in range(n):
  i=k/n;j=(k+1)/n
  face([point(a,r,k),point(a,r,k+1),point(b,r2 or r,k+1),point(b,r2 or r,k)],t,[(i,1),(j,1),(j,0),(i,0)])
 if top:
  ring=[point(b,r2 or r,k)for k in range(n)]
  for k in range(n):
   def st(j):return (.5+.49*cos(tau*j/n),.5+.49*sin(tau*j/n))
   face([b,ring[k],ring[(k+1)%n]],top,[(.5,.5),st(k),st(k+1)])
up=Vector((0,0,1));pins=[]
for i,p in enumerate(d['rail']):
 a=xyz(p)
 def pin(z):return a+z*up
 height=1.06+.11*cos(i*2.7)
 tube(pin(-.52),pin(.21),.227,'metal',8,'metal',.194)
 tube(pin(.17),pin(.27),.219,'copper',8,'copper')
 tube(pin(.24),pin(height),.122,'base',8,'metal',.1)
 tube(pin(height-.32),pin(height-.245),.159,'copper',10,'copper')
 tube(pin(height-.12),pin(height+.065),.159,'metal',10,'copper')
 tube(pin(height+.06),pin(height+.145),.135,'copper',10,'copper',.062)
 pins.append(pin(height-.185))
for i,(a,b)in enumerate(zip(pins,pins[1:])):
 if i in (3,7):continue
 sag=.51+.12*sin(3*i)
 def node(j):
  t=j/12
  return a.lerp(b,t)-up*(4*sag*t*(1-t))
 for j in range(12):
  tube(node(j),node(j+1),.064,'cable',8)
  if j in (0,11):
   tube(node(j).lerp(node(j+1),.34),node(j).lerp(node(j+1),.62),.089,'copper',8,'metal')
export('Line',v,f,uv)

