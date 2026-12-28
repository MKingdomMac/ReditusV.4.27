"""Run in Blender background mode. Units below are Unreal centimetres."""
from pathlib import Path
import bpy, math, random
from mathutils import Vector as V
assert bpy.app.background
bpy.ops.wm.read_factory_settings(use_empty=True)
out=Path(__file__).resolve().parent
verts=[];faces=[];uv=[]
def quad(points,t=2,w=0.32,h=.06,offset=0):
    n=len(verts)
    verts.extend([(p[0]*.01,-p[1]*.01,p[2]*.01) for p in points])
    faces.append((n+3,n+2,n+1,n))
    u=t*.25+.0015
    z=u+min(.247,w*.247)
    uv.extend([(u,1-offset),(z,1-offset),(z,1-offset-h),(u,1-offset-h)])
def solid(mid,x,y,z,t):
    for a,b,c in [(x,y,z),(y,z,x),(z,x,y)]:
        for side in [-1,1]:
            o=mid+a*side;d=b*side
            quad([o-d-c,o+d-c,o+d+c,o-d+c],t,max(.07,b.length/245),max(.003,c.length/2520),.045)
def box(x,y,z,w,d,h,t=2):
    solid(V((x,y,z)),V((w*.5,0,0)),V((0,d*.5,0)),V((0,0,h*.5)),t)
def beam(a,b,width,depth,t=2):
    a,b=V(a),V(b)
    z=(b-a)/2
    x=z.cross(V((0,1,0))).normalized()
    y=z.normalized().cross(x)
    solid((a+b)/2,x*(width/2),y*(depth/2),z,t)
def export(n):
    m=bpy.data.meshes.new(n);m.from_pydata(verts,[],faces);m.update()
    ob=bpy.data.objects.new(n,m);bpy.context.collection.objects.link(ob)
    layer=m.uv_layers.new(name='Dustway')
    for l in m.loops:layer.data[l.index].uv=uv[l.vertex_index]
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=ob;ob.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(out/(n+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_tspace=True,use_triangles=True,add_leaf_bones=False)
    print(n,len(faces)*2,'triangles')
    verts.clear();faces.clear();uv.clear()
random.seed(81)
# Match the UV strips on the Northwest Pass highway. Asphalt only at Z=0.
for i in range(-14,14):
    x=i*250
    quad([(x,-388,0),(x+250,-388,0),(x+250,872,0),(x,872,0)],0,1,250/5100,(x+45)/5100)
    uv[-4:]=[(.0015,1-(x+45)/5100),(.0015,1-(x+295)/5100),(.2485,1-(x+295)/5100),(.2485,1-(x+45)/5100)]
box(0,242,-57,7000,1260,112,2)
for y in (-402,886):
    side=1 if y<0 else -1
    for i in range(-14,14):
        x=i*250
        box(x+125,y,-36,249,42,106,2)
        box(x+125,y,-76,248,57,12,3)
        if abs(x)>2000 or (y<0 and i in (-7,-6,-3,-2,1,2,5,6)) or (y>0 and abs(x)>1250):
            box(x,y,48,47,51,77)
            box(x,y,89,54,59,12,3)
            box(x,y,97,44,49,5)
            box(x,y,25,54,56,9,3)
        elif y<0:
            box(x,y,29,36,34,38)
            box(x,y,50,42,38,7,3)
        if y<0 and i not in [-5,3,-4,5]:
            box(x+125,y,34,247,18,33)
            box(x+125,y,53,248,22,8,3)
            box(x+125,y+8,26,248,9,5,3)
        if abs(x)>1250:
            beam((x,y,-108),(x+246,y,-287),13,26)
            beam((x+246,y,-108),(x,y,-287),13,26)
    box(0,y,-293,7000,41,22,2)
    for i in (-3,-2,2,3):
        x=i*931
        box(x,y,-1193,150,125,2120)
        box(x,y,-336,241,163,75,3)
        box(x,y,-434,199,147,130)
        box(x,y,-736,162,136,45,3)
        for s in (-1,1):beam((x,y,-806),(x+s*459,y,-296),63,72)
# Shattered barriers and frayed uprights.
for x in [-1190,-990,-887,864,928,1310]:
    beam((x,-398,6),(x+random.randint(-82,65),-398,random.randint(90,166)),9,13,3)
for x in [-3200,-2600,-1900,1800,2400,3100]:
    box(x,242,1.2,29,1246,3)
    for y in range(-340,865,100):box(x,y,3.7,8,8,2,3)
export('SM_DH_LastSpan')
# Steel suspension piers and backlit broken wires on their own pivot.
for x,s in [(-1280,-1),(1280,1)]:
    for dx in (-66,66):
        box(x+dx,0,-401,49,95,2180,2)
        box(x+dx,0,21,63,123,96)
        for z in (89,326,620,687):
            box(x+dx,0,z,65,117,18,3)
    for j in range(-8,5):
        z=j*124
        beam((x-60,0,z),(x+60,0,z+117),15,29,2)
        beam((x+60,5,z),(x-60,5,z+117),15,29,2)
        box(x,0,z,152,50,12,3)
    box(x,0,708,225,135,42,2)
    box(x,0,735,241,149,16,3)
    for i in [-1,1]:box(x+62*i,0,765,37,43,50,2)
    for height,y,t in [(651,15,2),(735,-24,3)]:
        def point(v):return (s*(1280+v),y,height-920*(1-(1-v/1840)**2))
        for j in range(16):
            beam(point(j*115),point((j+1)*115),11,10,t)
    # One severed main cable and a few surviving suspension stays.
    def point(v):return (s*(1280-v),23,682-1.20*v+.00059*v*v)
    for j in range(6):
        beam(point(j*107),point((j+1)*107),12,15)
        if j:
            x1,y1,z1=point(j*107)
            beam((x1,y1,z1),(x1,y1,67),5,6,3)
    u=point(642)
    for i in range(3):beam(u,(u[0]-s*(51+i*28),23,u[2]-48-i*i*38),4,5,2)
    for dx in [0,39]:
        beam((x+s*dx,0,716),(x+s*(233+dx),0,-290),17,26,2)
export('SM_DH_SplitPylons')

