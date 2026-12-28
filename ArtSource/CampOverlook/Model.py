"""Blender 4.5 background build. Centimetres, +Y north in Blender, -Y in Unreal.
UV0 is a planar projection for tangents. UV1 and UV2 hold paint and emission.
"""
import bpy,math,random,json
from math import pi,sin,cos,radians,atan2
from mathutils import Vector as V,Matrix
from pathlib import Path
out=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
rng=random.Random(410)
rand,choice=rng.uniform,rng.choice
X,Y,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
meta={}
def start():
 global pts,faces,paints,hulls,lantern_faces
 lantern_faces=set()
 pts=[];faces=[];paints=[];hulls=[]
def paint(c,f=1):
 if type(c)==str:c=tuple(bytes.fromhex(c))
 return tuple(min(255,max(0,int(q*f))) for q in c)
def face(p,c,g=0):
 j=len(pts);pts.extend(tuple(v*.01 for v in q) for q in p)
 faces.append(tuple(range(j,j+len(p))));paints.append((*paint(c),g))
def box(x,y,z,w,d,h,c,a=0,g=0,tilt=0,pitch=0):
 m=Matrix.Rotation(a,3,'Z')@Matrix.Rotation(tilt,3,'Y')@Matrix.Rotation(pitch,3,'X')
 v=[V((x,y,z))+m@V((i*w*.5,j*d*.5,k*h*.5)) for k in (-1,1) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
 for ids,f in [((0,3,2,1),.62),((0,1,5,4),.96),((1,2,6,5),.8),((2,3,7,6),.85),((3,0,4,7),.9),((4,5,6,7),1.1)]:
  face([v[i] for i in ids],paint(c,f),g)
def beam(p,q,w,c,d=None,g=0):
 v=V(q)-V(p);m=(V(q)+V(p))*.5
 box(*m,v.length,w,d or w,c,atan2(v.y,v.x),g,-atan2(v.z,math.hypot(v.x,v.y)))
def bar(p,q,r,c,n=8,r2=None,g=0):
 a,b=V(p),V(q);u=(b-a).normalized();t=u.orthogonal().normalized();s=u.cross(t)
 ring=lambda P,R:[P+R*(t*cos(i*2*pi/n)+s*sin(i*2*pi/n)) for i in range(n)]
 v=ring(a,r);e=ring(b,r if r2 is None else r2)
 face(v[::-1],paint(c,.7),g);face(e,paint(c,1.1),g)
 for i in range(n):face([v[i-1],v[i],e[i],e[i-1]],paint(c,.95+.13*sin((i+.6)*2*pi/n)),g)
def plate(poly,z,h,c,g=0):
 p=[V((x,y,z)) for x,y in poly];q=[x+Z*h for x in p]
 face(p[::-1],paint(c,.7),g);face(q,c,g)
 for i in range(len(p)):face([p[i-1],p[i],q[i],q[i-1]],paint(c,.71),g)
def hull(x,y,z,w,d,h,a=0,pitch=0):hulls.append(((x,y,z),(w,d,h),a,pitch))
def arc(x,y,z,r,c,w,lo=0,hi=pi,n=18,wall=True,g=0):
 def q(t):return (x+r*cos(t),y,z+r*sin(t)) if wall else (x+r*cos(t),y+r*sin(t),z)
 for i in range(n):beam(q(lo+i*(hi-lo)/n),q(lo+(i+1)*(hi-lo)/n),w,c,g=g)
def lantern_material():
 # Real pixels live in the Aseprite file. The FBX carries only UVs and a slot.
 mat=bpy.data.materials.get('M_RC2_Lantern')
 if mat:return mat
 mat=bpy.data.materials.new('M_RC2_Lantern')
 mat.use_nodes=True
 tree=mat.node_tree
 tex=tree.nodes.new('ShaderNodeTexImage')
 tex.image=bpy.data.images.load(str(out/'T_RC2_Lantern.png'))
 tex.image.pack()
 tex.interpolation='Closest'
 tex.location=(-385,320)
 bsdf=tree.nodes.get('Principled BSDF')
 tree.links.new(tex.outputs['Color'],bsdf.inputs['Base Color'])
 tree.links.new(tex.outputs['Alpha'],bsdf.inputs['Alpha'])
 tree.links.new(tex.outputs['Color'],bsdf.inputs['Emission Color'])
 bsdf.inputs['Emission Strength'].default_value=1.0
 return mat
def emit(name):
 n='SM_RC2_'+name
 m=bpy.data.meshes.new(n);m.from_pydata(pts,[],faces);m.update()
 assert not m.validate(),n
 m.uv_layers.new(name='Surface');m.uv_layers.new(name='PaintRG');m.uv_layers.new(name='PaintB_Light')
 m.color_attributes.new(name='Preview',type='BYTE_COLOR',domain='CORNER')
 surf,uv,blue=m.uv_layers
 preview=m.color_attributes['Preview']
 for f,(r,gr,b,g) in zip(m.polygons,paints):
  axis=max(range(3),key=lambda j:abs(f.normal[j]))
  for j in f.loop_indices:
   pos=m.vertices[m.loops[j].vertex_index].co
   surf.data[j].uv=(pos[(axis+1)%3],pos[(axis+2)%3])
   uv.data[j].uv=(r/255,1-gr/255);blue.data[j].uv=(b/255,1-g)
   preview.data[j].color_srgb=(r/255,gr/255,b/255,1)
 if lantern_faces:
  m.materials.append(bpy.data.materials.get('Swatches') or bpy.data.materials.new('Swatches'))
  m.materials.append(lantern_material())
  for index in lantern_faces:
   poly=m.polygons[index]
   assert len(poly.loop_indices)==4
   poly.material_index=1
   for j,coord in zip(poly.loop_indices,((0,0),(1,0),(1,1),(0,1))):
    surf.data[j].uv=coord
 if 'unwrap_court' in globals():
  unwrap_court(m,surf,blue)
 obj=bpy.data.objects.new(n,m);scene.collection.objects.link(obj)
 group=[obj]
 for i,(p,d,a,t) in enumerate(hulls):
  bpy.ops.mesh.primitive_cube_add(size=1,location=tuple(k*.01 for k in p))
  b=bpy.context.object;b.name='UCX_'+n+'_%02d'%i;b.dimensions=tuple(k*.01 for k in d)
  bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
  b.rotation_euler=(t,0,a);b.hide_render=True;group.append(b)
 bpy.ops.object.select_all(action='DESELECT')
 for ob in group:ob.select_set(True)
 bpy.context.view_layer.objects.active=obj
 bpy.ops.export_scene.fbx(filepath=str(out/(n+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False,colors_type='NONE')
 for ob in group[1:]: ob.hide_set(True)
 meta[name]=[len(faces),len(hulls)]
 print('Built',n,meta[name])
 start()
coal='241b21';iron='4b3731';umber='653621';wood='884628';rim='b96d39';gold='dd9742';shine='ffe59c';verd='42837c'
