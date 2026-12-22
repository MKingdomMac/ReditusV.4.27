"""Blender 5.2 background only. Run Surface.cjs first, then blender -b --factory-startup -P Haulage.py
Use -- --proof to render the finished UVs. Units at export are metres. Local X runs nose to tail
on the hauler and across the opening on the barricade. A single material per object.
"""
import bpy, math, sys
from pathlib import Path
from math import sin, cos, pi, radians
from mathutils import Vector, Euler
out=Path(__file__).resolve().parent
if not bpy.app.background: raise RuntimeError("Use a background Blender process.")
bpy.ops.wm.read_factory_settings(use_empty=True)
V=Vector
X,Y,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
def rect(t):
    a,b,c,d=t
    return [(a,b),(c,b),(c,d),(a,d)]
def tile(t,lo,hi):
    a,b,c,d=t
    return a+(c-a)*lo,b,a+(c-a)*hi,d
def begin(n,unit):
    global verts,faces,uvs,scale,name,colliders,offset
    name='SM_DH_'+n
    verts=[]; faces=[]; uvs=[]; scale=unit; colliders=[]; offset=V((0,0,0))
def face(ps,uv):
    if len(uv)==4 and type(uv[0]) in (float,int): uv=rect(uv)
    assert len(ps)==len(uv)
    first=len(verts)
    verts.extend(tuple((V(p)+offset)*scale) for p in ps)
    faces.append(tuple(range(first,len(verts))))
    uvs.extend((u/1536,1-v/1024) for u,v in uv)
def box(p,size,front,top=None,end=None,angles=(0,0,0),back=None):
    mat=Euler(tuple(map(radians,angles))).to_matrix()
    a,b,c=[mat@axis*length*.5 for axis,length in zip((X,Y,Z),size)]
    for i,(normal,u,v,tex) in enumerate([(b,a,c,front),(c,a,-b,top or front),(a,b,c,end or front)]):
        for s in (-1,1):
            ctr=V(p)+s*normal
            face([ctr-u+v,ctr+u+v,ctr+u-v,ctr-u-v],back if back and i==0 and s==1 else tex)
def col(p,sizes):
    colliders.append((V(p)+offset,V(sizes)))
def band(a,b,t,repeat=1):
    for i in range(len(a)):
        j=(i+1)%len(a)
        face([a[i],a[j],b[j],b[i]],tile(t,(i*repeat%len(a))/len(a),(i*repeat%len(a)+repeat)/len(a)))
def circle(uv,r,n=16):
    return [(uv[0]+r*cos(i*2*pi/n),uv[1]-r*sin(i*2*pi/n)) for i in range(n)]
def tube(p,q,r,t,cap=None,n=10,r2=None,repeat=1):
    p,q=V(p),V(q); ax=(q-p).normalized()
    a=ax.cross(Y if abs(ax.y)<.9 else Z).normalized()
    b=ax.cross(a)
    A=[cos(2*i*pi/n)*a+sin(2*i*pi/n)*b for i in range(n)]
    l=[p+d*r for d in A]; h=[q+d*(r2 or r) for d in A]
    band(l,h,t,repeat)
    if not cap:cap=t
    if len(cap)==4:
        u,v,f,g=cap
        cap=[((u+f)/2+(f-u)*.49*cos(2*i*pi/n),(v+g)/2+(g-v)*.49*sin(2*i*pi/n)) for i in range(n)]
    face(l,cap); face(h,cap)
def cord(ps,r,t):
    for p,q in zip(ps,ps[1:]):tube(p,q,r,t,n=6)
def plate(poly,d,w,t,ref=None):
    # Extrude a polygon drawn in the vertical XZ plane.
    a=[(x,d-w/2,z) for x,z in poly]; b=[(x,d+w/2,z) for x,z in poly]
    face(a,ref);face(b,ref)
    for i in range(len(a)): face([a[i-1],a[i],b[i],b[i-1]],t)
def build():
    m=bpy.data.meshes.new(name);m.from_pydata(verts,[],faces);m.update()
    obj=bpy.data.objects.new(name,m);bpy.context.collection.objects.link(obj)
    layer=m.uv_layers.new(name='Paint')
    for l in m.loops:layer.data[l.index].uv=uvs[l.vertex_index]
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True);bpy.context.view_layer.objects.active=obj
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.remove_doubles(threshold=.00002)
    bpy.ops.mesh.quads_convert_to_tris(quad_method='BEAUTY',ngon_method='BEAUTY')
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode='OBJECT');m.update()
    assert not m.validate(verbose=True)
    for i,(p,sizes) in enumerate(colliders):
        bpy.ops.mesh.primitive_cube_add(size=1,location=p*scale)
        c=bpy.context.object;c.name='UCX_'+name+'_%02d'%i;c.dimensions=sizes*scale
        bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
        c.hide_render=True
    bpy.ops.object.select_all(action='DESELECT')
    for c in bpy.context.scene.objects:
        if c==obj or c.name.startswith('UCX_'+name):c.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False)
    print(name,'triangles',len(m.polygons),'bounds',list(obj.dimensions),'collision',len(colliders))
    return obj

# Tractor. Draft in pixels of the side and nose elevations.
begin('AirshipHauler',.0063)
offset=V((-1160,0,0))
iron=(342,74,389,126);night=(5,531,302,568)
red=(1120,668,1465,725); ochre=(1138,552,1402,645)
gold=(332,47,400,58);brass=(1228,396,1240,425)
steel=(1223,871,1316,973); blue=(1108,871,1203,974);wood=(1119,750,1336,833)
tread=(1083,377,1147,479);belt=(282,664,312,819); hub=(681,354,720,393)
# A faceted bonnet with uninterrupted artwork and a dedicated radiator.
def hoodring(x,w,h):
    return [(x,u*w,495-v) for u,v in [(-1,350),(-1,226),(-.88,h+18),(-.62,h),(0,h-5),(.62,h),(.88,h+18),(1,226),(1,350)]]
last=None
for x,w,h in [(222,79,182),(261,87,171),(344,88,157),(451,89,156),(482,95,150),(550,96,162)]:
    ring=hoodring(x,w,h)
    if last:
        for j in range(len(ring)-1):
            f=[last[j],ring[j],ring[j+1],last[j+1]]
            if j in (3,4): face(f,[(1138+(.82*(a-222)),598+b*.74) for a,b,c in f])
            else: face(f,[(a,495-c) for a,b,c in f])
        face([last[-1],ring[-1],ring[0],last[0]],iron)
    else:face(ring,[(1256+b,495-c) for a,b,c in ring])
    last=ring
face(last,iron if len(last)==4 else [(1256+b,495-c) for a,b,c in last])
box((238,0,220),(38,171,179),(225,223,260,337),gold,(1168,178,1344,359))
box((193,0,97),(101,265,65),(154,361,253,429),red,(1135,366,1380,429))
box((523,0,101),(572,199,60),red,iron,iron)
box((281,0,131),(112,159,44),iron,iron,red)
# The cab and visor. Use the side shards on the windshield to keep the painted exhaust off the glass.
rim=[(493,144),(512,86),(811,86),(813,263),(587,330),(556,178)]
plate([(x,495-y)for x,y in rim],0,218,iron,rim)
box((680,0,276),(263,210,132),(582,177,801,228),iron,ochre)
box((665,0,411),(310,240,20),(556,72,820,86),ochre,(1139,63,1210,88))
box((655,0,432),(274,226,26),red,(1140,553,1398,644),red)
for s in (-1,1):
    box((549,s*55,366),(11,107,89),(541,102,562,162),red,(591,87,688,174),angles=(0,21,0))
    box((659,s*109,470),(240,7,7),gold)
    box((697,s*109,447),(188,6,6),gold)
    for x in (558,612,675,740,790):box((x,s*109,454),(6,7,36),brass)
    box((488,124*s,131),(100,52,19),(457,354,514,369),(453,339,495,367),gold,angles=(0,4,0))
    tube((198,105*s,217),(244,105*s,217),30,brass,circle((1364 if s==-1 else 1146,278),30,14),14)
    if s==-1:cord([(202,-110,197),(191,-113,174),(198,-115,147)],3,iron)
    tube((554,s*111,324),(578,s*111,403),8,red)
    box((546,s*56,390),(113,113,10),ochre,ochre,red,angles=(0,-14,0))
# Exposed smokestack and tow loop.
for z,h,a,b,t in [(333,32,33,31,gold),(365,62,26,26,iron),(427,13,29,39,brass),(440,8,39,40,gold),(448,22,39,22,brass),(470,6,25,25,gold)]:
    tube((365,0,z),(365,0,z+h),a,t,night,12,b)
loop=[(126,19*cos(i*pi/5),74+20*sin(i*pi/5)) for i in range(11)]
cord(loop,6,brass);box((138,0,98),(32,31,21),gold)
# Tread and fenders. The split sidewall has a folded section with a stepped, torn silhouette.
def wheel(x,z,r,d,w,src,s,blown=False):
    n=24 if r>80 else 16
    cx,cy,R=src
    def ring(q,y):
        ans=[]
        for i in range(n):
            a=2*pi*i/n
            b=.78 if blown and i in (21,22,23) else 1
            ans.append((x+q*b*cos(a),y*s,max(0,z+q*b*sin(a))))
        return ans
    rows=[ring(q,y) for q,y in [(r*.95,d-w/2),(r,d-w*.36),(r,d+w*.36),(r*.95,d+w/2)]]
    face(rows[0],circle((cx,cy),R*.93,n));face(rows[-1],circle((cx,cy),R*.95,n))
    for i in range(3): band(rows[i],rows[i+1],tread, n//2 if i==1 else n//4)
    tube((x,s*(d+w*.42),z),(x,s*(d+w*.61),z),r*.21,brass,hub,n=10)
    if blown:
        outline=[(758,441),(789,447),(805,407),(834,461),(882,481),(912,485),(858,486),(879,492),(827,489),(816,493),(786,476)]
        plate([(u,495-v) for u,v in outline],s*d,w*.86,tread,outline)
def fender(x,z,r,h,d,w,s,ends):
    def ring(rad,y):
        return [(x+rad*cos(a),s*y,z+rad*sin(a)) for a in [radians(ends[0]+i*(ends[1]-ends[0])/14) for i in range(15)]]
    a,b,c,e=ring(r,d),ring(r+h,d),ring(r+h,d-w),ring(r,d-w)
    for i in range(14):
        f=[a[i],b[i],b[i+1],a[i+1]]
        face(f,[(u,495-v) for u,_,v in f])
        face([b[i],b[i+1],c[i+1],c[i]],tile((1123,675,1459,718),i/14,(i+1)/14))
        face([c[i],c[i+1],e[i+1],e[i]],iron);face([e[i],e[i+1],a[i+1],a[i]],iron)
    for j in (0,-1):face([a[j],b[j],c[j],e[j]],gold)
for s in (-1,1):
    wheel(371,75,76,133,55,(373,424,76),s)
    wheel(695,124,146,143,84,(699,373,148),s,s<0)
    fender(371,75,85,16,170,92,s,(-3,149))
    fender(695,124,161,26,192,106,s,(17,168))
# Coupled, dropped-deck trailer, with a visible fifth-wheel pin beneath the goose neck.
tube((698,0,127),(698,0,219),44,iron)
poly=[(724,206),(912,206),(940,226),(1005,361),(953,362),(900,253),(724,253)]
plate([(x,495-y) for x,y in poly],0,152,red,[(1134+(x-724)*1.12,673+(y-206)*.3) for x,y in poly])
box((1520,0,121),(1220,306,36),red,wood,red)
for i in range(16):
    box((950+76*i,0,142),(75,296,10),iron,wood,red)
for s in (-1,1):
    for i in range(5):box((1033+244*i,152*s,126),(244,12,41),red,gold,red)
    for x in (995,1109,1938,2051):
        wheel(x,53,54,122,51,(1429,897,89),s)
        box((x,129*s,110),(112,68,12),red,gold,red)
for x in (995,1109,1938,2051):
    tube((x,-119,54),(x,119,54),17,iron)
box((1522,0,98),(1173,141,30),iron)
col((493,0,149),(690,322,300))
col((682,0,352),(256,198,132))
col((1490,0,86),(1288,285,172))
col((1480,0,313),(1012,296,322))


# Airship hull. The section radii follow the painted elevation with narrow raised leather belts.
offset+=X*907
def hull(x,r):
    return [(x,1.045*r*sin(t),346+r*cos(t))for t in [i*pi/12 for i in range(24)]]
prev=None
for x,r in [(39,23),(47,49),(72,82),(110,110),(142,127),(188,142),(236,149),(267,150),(275,155),(317,155),(324,150),(483,150),(712,150),(818,149),(828,154),(866,154),(873,146),(925,125),(980,99),(1025,69),(1051,38)]:
    ring=hull(x,r)
    if prev:
        for j in range(24):
            f=[prev[j-1],ring[j-1],ring[j],prev[j]]
            if j in (0,1,12,13):
                if x in (317,866): tex=belt
                elif j in (12,13):tex=(344,905,486,944)
                else:tex=(1227,879,1311,934)
                face(f,tex)
            else:face(f,[(u,1146-v) for u,_,v in f])
    else:face(ring,circle((1248,903),22,24))
    prev=ring
face(ring,circle((1269,922),43,24))
for x in (295,846):
    # Outrigger supports and straps reach the bed on both sides.
    box((x,0,176),(95,313,60),red,wood,iron)
    for s in (-1,1):
        box((x,s*119,209),(98,78,113),wood,wood,iron,angles=(-s*28,0,0))
        box((x,s*156,223),(43,12,166),belt,belt,belt)
        box((x,s*167,195),(58,15,60),(271,862,329,921),brass,brass)
for s in (-1,1):
    for x,w,h in [(377,260,59),(548,215,76)]:
        cord([(x+t*w/10,s*99,235-h*sin(t*math.pi/10))for t in range(11)],5,iron)
def airpart(points,thick,trim):
    plate([(x,1146-y)for x,y in points],0,thick,trim,points)
airpart([(367,648),(390,614),(530,583),(735,576),(779,652)],124,steel)
airpart([(572,646),(614,580),(741,580),(768,649)],137,steel)
box((673,0,570),(158,157,15),(602,566,749,582),steel,steel)
box((647,0,490),(250,158,21),steel,steel,steel)
airpart([(863,658),(942,575),(977,559),(1000,555),(1080,553),(1075,568),(1063,569),(1020,726)],31,blue)
airpart([(888,908),(1014,857),(1031,920),(1054,965),(964,966)],25,blue)
# Both rotors are horizontal. The tail fan is normal to X and centred on the tail spindle.
for x,z,a in [(312,492,11),(750,518,110)]:
    tube((x,0,z),(x,0,608),21,iron,steel,10,10)
    tube((x,0,590),(x,0,611),16,steel,steel)
    for s in (-1,1):
        v=(s*67*cos(radians(a)),s*67*sin(radians(a)))
        box((x+v[0],v[1],605),(125,40,9),steel,steel,blue,angles=(0,0,a))
    tube((x,0,608),(x,0,622),14,steel,steel,10,6)
tube((1048,0,346),(1120,0,346),15,iron,steel)
tube((1111,0,346),(1143,0,346),22,steel,steel)
for i in range(6):
    a=i*math.pi/3
    box((1126,51*cos(a),346+51*sin(a)),(13,73,23),iron,iron,(1226,875,1314,965),angles=(60*i,18,0))
rings=[[(x,r*cos(i*pi/10),346+r*sin(i*pi/10))for i in range(20)]for x,r in [(1111,91),(1111,103),(1140,103),(1140,91)]]
for i in range(4):band(rings[i-1],rings[i],iron if not i else steel,10)
hauler=build()

# A matched pair of scrap roadblocks with a single pivot on the road stripe.
begin('ScrapBarricade',.01)
tin=(17,20,756,301); gate=(785,17,1518,306); rim=(542,754,970,819)
plateTex=(832,914,1516,997); beam=(17,758,516,821); rail=(997,809,1519,874)
chev=(17,582,511,739);gold=(16,928,804,996); rust=(856,917,979,997)
plank=(997,715,1515,783); bone=(997,649,1454,703);pipe=(15,845,965,904)
tyre=(1040,340,1290,411); deep=(130,565,390,575)
def tire(p,r,slope):
    mat=Euler(tuple(map(radians,slope))).to_matrix()
    rings=[[(V(p)+mat@V((q*r*cos(i*pi/9),q*r*sin(i*pi/9),h*r))) for i in range(18)] for q,h in [(.53,-.29),(.91,-.29),(1,-.21),(1,.21),(.91,.29),(.53,.29)]]
    for j in range(6):
        if j==0:band(rings[-1],rings[0],deep)
        elif j==3:band(rings[2],rings[3],tyre,3)
        else:
            uv0=circle((1410,442),[61,104,111,111,104,61][j-1],18)
            uv1=circle((1410,442),[61,104,111,111,104,61][j],18)
            for k in range(18):face([rings[j-1][k-1],rings[j-1][k],rings[j][k],rings[j][k-1]],[uv0[k-1],uv0[k],uv1[k],uv1[k-1]])
def drum(x,y):
    for z,h,r in [(0,89,31),(0,4,33),(26,4,33),(59,4,33),(86,4,33)]:
        tube((x,y,z),(x,y,z+h),r,(662,555,829,329) if h>5 else (660,483,831,496),circle((936,446),87,16),16,repeat=2)
def jersey(x,y,angle):
    mat=Euler((0,0,radians(angle))).to_matrix()
    rings=[]
    for z,l,d,v in [(-4,127,34,557),(13,127,34,526),(44,119,17,455),(81,118,15,370),(86,114,12,361)]:
        rings.append(([V((x,y,z))+mat@V((s*l,a*d,0)) for s,a in [(-1,-1),(1,-1),(1,1),(-1,1)]],v,l))
    for (a,v,l),(b,w,t) in zip(rings,rings[1:]):
        for i in range(4):
            tex=[(326-2.4*l,v),(326+2.4*l,v),(326+2.4*t,w),(326-2.4*t,w)] if i%2==0 else (184,v,249,w)
            face([a[i],a[(i+1)%4],b[(i+1)%4],b[i]],tex)
    face(rings[0][0],rust);face(rings[-1][0],(44,396,611,423))
    for i in (-81,81):
        q=V((x,y,85))+mat@(X*i)
        cord([q+mat@V((8*cos(j*pi/6),0,9*sin(j*pi/6)))for j in range(7)],2.4,rim)
for s in (-1,1):
    # Deliberately different heights. Both faces point inward on each approach.
    jersey(s*271,-35,4*s)
    box((s*272,24,38),(249,58,67),plateTex,rust,rust)
    for t in (159,285,375):
        h=204 if s==-1 else 157
        box((s*t,30,h*.46),(15,21,h),beam,rust,rail,angles=(0,(-1 if t==159 else 3)*s,0))
        box((s*t,54,60),(13,11,146),rust,beam,rail,angles=(34,0,0))
    if s<0:
        box((-270,12,135),(262,13,122),tin,rim,rust,angles=(-6,5,0),back=gate)
        box((-296,2,139),(191,10,25),bone,plank,rust,angles=(0,-17,0))
        box((-264,35,147),(255,7,20),plank,bone,rust,angles=(0,15,0))
        box((-264,9,196),(259,16,11),beam,rim,rail,angles=(0,5,0))
    else:
        box((269,13,112),(263,11,100),gate,beam,rail,angles=(-6,4,0),back=tin)
        box((321,1,164),(163,12,18),bone,plank,rust,angles=(0,13,0))
        box((323,43,87),(153,12,22),plank,rim,rail,angles=(0,-23,0))
    for d in (-1,1):
        # Keep arrows pointing at the centre of the road in world space.
        box((207*s,-10 if d<0 else 51,127 if s<0 else 111),(135,9,43),chev if s<0 else (510,582,17,739),gold,rust,angles=(0,6*s,0))
    box((s*159,26,112),(11,18,224 if s<0 else 186),gold,rust,rim)
    col((s*268,-2,85),(270,135,176 if s<0 else 160))
# Rusting pipe, ripped cloth, tire stacks and salvage drums.
box((-178,4,201),(17,18,165),beam,rust,rail,angles=(0,-6,0))
for i in range(3):
    box((-185,4,266-i*6),(22,24,4),gold,rust,gold)
tube((-183,4,209),(-189,4,305),4,rim,rust)
# Torn cloth has an actual sawtooth silhouette. Its loose forks trail away from the opening.
outline=[(570,583),(701,596),(762,608),(830,602),(882,612),(816,622),(775,645),(823,669),(862,679),(791,690),(762,675),(736,694),(659,704),(630,723),(570,729)]
plate([(-186-(x-570)*.36,293-(y-580)*.38)for x,y in outline],3,2,deep,outline)
drum(-360,71);drum(335,-92)
for x,y,count in [(-345,-91,3),(239,88,2)]:
    for i in range(count):tire((x+4*i,y-i*3,10+20*i),35,(0,0,30*i))
tire((254,-98,36),39,(68,9,-18))
tire((-255,-92,37),38,(66,-10,14))
for s in (-1,1):
    col((s*314,-93,35),(146,62,73))
    col((s*290,79,30),(166,57,62))
barricade=build()


if '--proof' in sys.argv:
    sc=bpy.context.scene
    sc.render.engine='CYCLES';sc.cycles.samples=5;sc.cycles.max_bounces=2;sc.cycles.use_denoising=True
    sc.world=bpy.data.worlds.new('Sky');sc.world.color=(.43,.43,.51)
    sc.view_settings.view_transform='Standard'
    cam=bpy.data.cameras.new("Survey")
    camera=bpy.data.objects.new("Camera",cam);sc.collection.objects.link(camera);sc.camera=camera
    cam.type='ORTHO'
    bpy.ops.mesh.primitive_plane_add(size=155,location=(0,0,-.007))
    floor=bpy.context.object
    floor.data.materials.append(bpy.data.materials.new('Dust'))
    fc=floor.data.materials[0];fc.use_nodes=True
    fc.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.13,.103,.115,1)
    bpy.ops.object.light_add(type='SUN',location=(-5,2,6))
    sun=bpy.context.object;sun.data.energy=2.55;sun.data.angle=.13;sun.rotation_euler=(.43,-.5,-.22)
    for ob,n in [(hauler,'Hauler'),(barricade,'Barricade')]:
        mat=bpy.data.materials.new(n);mat.use_nodes=True;ob.data.materials.append(mat)
        nn=mat.node_tree.nodes; link=mat.node_tree.links.new; bs=nn.get('Principled BSDF')
        def node(kind):return nn.new('ShaderNode'+kind)
        def image(slot):
            t=node('TexImage');t.image=bpy.data.images.load(str(out/('T_DH_'+n+slot+'.png')));t.interpolation='Closest'
            if slot:t.image.colorspace_settings.name='Non-Color'
            return t.outputs[0]
        c=image('');link(c,bs.inputs['Base Color']);link(c,bs.inputs['Emission Color']);bs.inputs['Emission Strength'].default_value=.14
        channels=node('SeparateColor');link(image('_ORM'),channels.inputs[0]);link(channels.outputs[1],bs.inputs['Roughness']);link(channels.outputs[2],bs.inputs['Metallic'])
        invert=node('VectorMath');invert.operation='MULTIPLY_ADD';invert.inputs[1].default_value=(1,-1,1);invert.inputs[2].default_value=(0,1,0)
        link(image('_N'),invert.inputs[0]);nm=node('NormalMap');link(invert.outputs[0],nm.inputs['Color']);link(nm.outputs[0],bs.inputs['Normal'])
    for obj,n,w,h,dx,dy,dz,tz,size in [(hauler,'Hauler',1640,782,-8,-17,7,1.86,14.85),(barricade,'Barricade',1344,650,3,-15,7,1.21,9.6),(hauler,'Rear',1248,678,9,15,8,1.69,14.45)]:
        barricade.hide_render=obj!=barricade;hauler.hide_render=obj!=hauler
        camera.location=(dx,dy,dz);camera.rotation_euler=(V((0,0,tz))-camera.location).to_track_quat('-Z','Y').to_euler()
        cam.ortho_scale=size;sc.render.resolution_x=w;sc.render.resolution_y=h;sc.render.resolution_percentage=100
        sc.render.filepath=str(out/(n+'Preview.png'));bpy.ops.render.render(write_still=True)

