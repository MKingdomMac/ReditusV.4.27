"""Camp V2 modular scenery. Run with Blender --background --python BuildCamp.py."""
from pathlib import Path
import bpy, math, json, random
from mathutils import Vector as V
assert bpy.app.background
bpy.ops.wm.read_factory_settings(use_empty=True)
out=Path(__file__).resolve().parent
faces=[]; verts=[]; uv=[]; slots=[]; materials={}
random.seed(201)
def face(points,mat):
    n=len(verts)
    verts.extend((p[0]*.01,-p[1]*.01,p[2]*.01) for p in points)
    faces.append(tuple(n+i for i in reversed(range(len(points)))))
    slots.append(mat)
    a,b,c=points[0],points[1],points[-1]
    x=(b-a).normalized(); y=x.cross(c-a).cross(x).normalized()
    d={'Wood':150,'Oak':142,'Sage':228,'Roof':180,'Rock':120,'Gravel':210,'Brick':160,'Iron':130,'Red':225,'Sand':165}.get(mat,125)
    u,v=random.random(),random.random()
    for p in points:uv.append((u+(p-a).dot(x)/d,v+(p-a).dot(y)/d))
def solid(mid,x,y,z,t):
    for a,b,c in [(x,y,z),(y,z,x),(z,x,y)]:
        for side in [-1,1]:
            o=mid+a*side;d=b*side
            face([o-d-c,o+d-c,o+d+c,o-d+c],t)
def box(x,y,z,w,d,h,t='Wood'):
    solid(V((x,y,z)),V((w*.5,0,0)),V((0,d*.5,0)),V((0,0,h*.5)),t)
def beam(a,b,width,depth,t='Oak'):
    a,b=V(a),V(b);z=(b-a)/2
    x=z.cross(V((0,1,0)) if abs(z.normalized().y)<.95 else V((1,0,0))).normalized()
    y=z.normalized().cross(x)
    solid((a+b)/2,x*width*.5,y*depth*.5,z,t)
def ring(x,y,z,r,rt,h,t='Iron',N=12):
    def circle(k,H):return [V((x+k*math.cos(i*2*math.pi/N),y+k*math.sin(i*2*math.pi/N),H)) for i in range(N)]
    l=circle(r,z);u=circle(rt,z+h)
    for j in range(N):face([l[j-1],l[j],u[j],u[j-1]],t)
    face(u,t);face(l[::-1],t)
def export(key):
    n='SM_RC_'+key
    m=bpy.data.meshes.new(n);m.from_pydata(verts,[],faces);m.update()
    ob=bpy.data.objects.new(n,m);bpy.context.collection.objects.link(ob)
    layer=m.uv_layers.new(name='Camp')
    for l in m.loops:layer.data[l.index].uv=uv[l.vertex_index]
    use=list(dict.fromkeys(slots));materials[n]=use
    for s in use:m.materials.append(bpy.data.materials.get(s) or bpy.data.materials.new(s))
    for i,p in enumerate(m.polygons):p.material_index=use.index(slots[i])
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=ob;ob.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(out/(n+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_tspace=True,use_triangles=True,add_leaf_bones=False)
    print(n,len(faces)*2,'triangles',use)
    verts.clear();faces.clear();uv.clear();slots.clear()
# Open livestock shelter. Recessed masonry feet, lap boards, separate roof courses.
for x in (-245,0,245):
    for y in (-130,130):
        box(x,y,15,39,39,40,'Rock')
        box(x,y,144,22,22,242,'Oak')
        for z in (36,205,232):box(x,y,z,25,25,7,'Iron')
        for s in (-1,1):
            if abs(x+80*s)<272:beam((x,y,165),(x+76*s,y,242),13,13)
for y in (-130,130):
    box(0,y,247,551,22,19)
    box(0,y,298,18,18,115)
    for s in (-1,1):
        beam((0,y,363),(s*293,y,237),22,19)
        beam((0,y,260),(s*103,y,318),12,13)
for i in range(11):
    box(0,-136,26+20*i,481,9,19,'Wood' if i%3 else 'Oak')
for s in (-1,1):
    for i in range(4):box(s*245,0,24+29*i,14,254,20,'Wood')
    box(s*245,0,245,20,290,18)
    for j in range(6):
        x=49*j
        beam((s*x,0,375-x*.43),(s*(x+55),0,375-(x+55)*.43),14,355,'Roof')
    for y in (-177,-113,-39,39,113,177):
        beam((0,y,387),(s*306,y,256),9,11,'Oak')
    beam((s*298,-187,248),(s*298,187,248),14,15)
box(0,0,386,24,376,18)
for x in (-164,160):
    box(x,158,208,5,5,63,'Iron');box(x,158,168,28,28,36,'Light')
    for z in (147,189):box(x,158,z,34,34,7,'Iron')
export('Byre')
# A simple section of paddock, built in 2 m bays.
for x in (-91,91):
    box(x,0,52,17,17,112,'Oak');box(x,0,108,20,20,7,'Wood')
    for z in (34,79):box(x,10,z,6,6,6,'Iron')
for z in (35,80):box(0,-5,z,200,11,16,'Wood')
export('Rail')
for x in (-75,75):box(x,0,13,15,70,26,'Oak')
for y in (-27,27):box(0,y,38,200,9,46)
for x in (-95,95):box(x,0,36,10,57,53)
box(0,0,40,182,46,8,'Water')
for x in (-73,73):
    for y in (-33,33):box(x,y,38,8,4,49,'Iron')
export('Trough')
for x in (-74,74):
    box(x,0,21,20,48,44,'Oak')
    box(x,0,39,27,53,10)
for y in (-12,12):box(0,y,50,198,22,12)
box(0,0,23,140,8,13)
export('Bench')
# Cooking frame and deep iron pot
for x in (-97,97):
    for y in (-53,53):
        beam((x,y,0),(x,-y*.16,185),11,11)
    box(x,0,156,17,19,12,'Iron')
box(0,0,165,239,12,12)
ring(0,0,75,27,41,32)
ring(0,0,107,41,36,21)
ring(0,0,126,43,43,7)
for x in (-37,37):beam((x,0,119),(x*.54,0,167),4,4,'Iron')
export('Kettle')
box(0,0,20,40,40,45,'Rock');box(0,0,132,16,16,191,'Oak')
box(0,19,224,15,78,12)
beam((0,0,180),(0,36,220),9,10)
box(0,48,204,6,6,35,'Iron')
box(0,48,165,30,30,43,'Light')
for z in (141,189):box(0,48,z,39,39,7,'Iron')
for x in (-15,15):
    for y in (33,63):box(x,y,165,3,3,48,'Iron')
ring(0,48,192,27,9,13,'Roof',8)
export('Lantern')
# Timber entrance, clear 4.6 m opening. No collision across the portal.
for s in (-1,1):
    x=256*s
    for z,d,h in ((41,84,90),(91,94,14),(109,69,24)):box(x,0,z,d,d,h,'Rock')
    box(x,0,219,42,44,280,'Oak')
    for z in (135,275,312,348):box(x,0,z,46,48,9,'Iron')
    beam((x,0,211),(145*s,0,320),24,26)
    box(223*s,22,241,31,12,137,'Red')
box(0,0,325,653,38,38)
box(0,0,353,682,54,18,'Oak')
for i in range(-12,13):
    h=32+round(30*(1-(i/12)**2))
    box(i*20,24,316-h/2,20,7,h,'Red')
    box(i*20,25,316-h,20,8,4,'Wood')
export('Arch')
# Brush meshes have a 100 cm footprint. The tilemap supplies the material and rotation.
for k in range(3):
    box(0,0,-5,100,100,11,'Gravel')
    for i in range(8):
        x=random.randint(-42,42); y=random.randint(-42,42)
        box(x,y,.88,random.randint(4,13),random.randint(4,10),1.3,'Rock')
    export('Path'+str(k))
for k in range(2):
    for i in range(3):
        for j in range(2):
            box(-25+50*j,0,10+22*i,48,64,21,'Rock')
    box(0,0,71,100,74,12,'Brick')
    export('Kerb'+str(k))
(out/'Materials.json').write_text(json.dumps(materials,indent=2))

