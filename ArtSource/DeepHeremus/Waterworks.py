"""Waterworks of the northern rose basin. Run in Blender 5 in background mode.
All meshes share this original 256px atlas and a ground-level pivot.
"""
import bpy, math, random, struct, zlib
from pathlib import Path
from math import pi,tau,sin,cos,atan2,hypot
from mathutils import Vector
out=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
rng=random.Random(74)
def ramp(s):return [bytes.fromhex(c) for c in s.split()]
iron=ramp('100f1b 191828 252536 343446 484959 636577 898a94 bcb5ab f4dca9')
gold=ramp('1e1320 3b2025 60332a 894934 b96839 db934b efb968 f5d894 fff3cb')
teal=ramp('101324 172332 203845 255155 356d68 509082 82b19a b3d0ae f3dfab')
red=ramp('1b1120 391725 642332 933032 c84130 e76037 ff9660 ffc078 fff2b2')
black=iron[0]
canvas=[black]*(256*256)
tiles={}
def tile(name,x,y,w,h,c=black):
    global X,Y,W,H
    X,Y,W,H=tiles[name]=(x,y,w,h)
    assert x>=2 and x+w<=254 and y>=2 and y+h<=254
    rect(0,0,w,h,c)
def dot(x,y,c):
    x,y=round(x),round(y)
    if 0<=x<W and 0<=y<H:canvas[(Y+y)*256+X+x]=c
def rect(x,y,w,h,c):
    for j in range(y,y+h):
        for i in range(x,x+w):dot(i,j,c)
def stroke(x,y,u,v,c):
    n=max(1,round(abs(u-x)),round(abs(v-y)))
    for j in range(n+1):dot(x+(u-x)*j/n,y+(v-y)*j/n,c)
def circle(x,y,r,c,cut=0):
    for j in range(-r,r+1):
        for i in range(-r,r+1):
            if cut<=hypot(i,j)<=r+.25:dot(x+i,y+j,c)
def rivet(x,y,p=gold):
    x,y=round(x),round(y)
    rect(x-1,y-1,3,3,p[1]);rect(x-1,y-1,2,2,p[4]);dot(x-1,y-1,p[7])
def bevel(x,y,w,h,p,n=4):
    rect(x,y,w,h,p[0]);rect(x+1,y+1,w-2,h-2,p[n-2]);rect(x+1,y+1,w-3,h-3,p[n+1])
    rect(x+2,y+2,w-5,h-5,p[n])
def pipe(points,p=gold):
    for d,k in [(3,0),(2,1),(1,3),(0,6),(-1,2)]:
        for (x,y),(u,v) in zip(points,points[1:]):
            stroke(x+d,y+d,u+d,v+d,p[k])
def patina(n,p=gold):
    for _ in range(n):
        x=rng.randrange(W);y=rng.randrange(H)
        rect(x,y,rng.choice((1,2,2,3)),1,p[rng.choice((1,2,3))])
        if rng.random()<.28:dot(x,y-1,p[5])
# Wreck pass. Pixel-scale holes and edge wear follow seams and fasteners.
rust=ramp('140f19 281821 432329 62302a 83402d a45634 bf7441 d99554 edb679')
silk=ramp('201825 38303b 56505a 776e69 9d9180 bcb599 d7d1b0 e8dec6 fff6dc')
def use(name):
    global X,Y,W,H
    X,Y,W,H=tiles[name]
def polyfill(points,c):
    for y in range(max(0,min(v for u,v in points)),min(H,max(v for u,v in points)+1)):
        cut=sorted(round(x+(y-v)*(u-x)/(w-v)) for (x,v),(u,w) in zip(points,points[1:]+points[:1]) if min(v,w)<=y<max(v,w))
        for a,b in zip(cut[::2],cut[1::2]):rect(a,y,b-a+1,1,c)
def stain(x,y,rx,ry,p=rust,level=4):
    for j in range(-ry,ry+1):
        for i in range(-rx,rx+1):
            d=(i/rx)**2+(j/ry)**2+.23*sin(i*1.14+j*.71)+.18*cos(j*1.91-i*.53)+rng.uniform(-.13,.13)
            if d<1:
                k=level-(d>.42)-(d>.82)+rng.choice([0,0,0,0,1,-1])
                if .73<d<1 and j>0 and rng.random()<.34:k=level+2
                dot(x+i,y+j,p[max(0,min(8,k))])
def drip(x,y,n):
    for i in range(n):
        dot(x,y+i,rust[2 if i<n*.72 else 3])
        if i<n*.48:dot(x+1,y+i,rust[4])
def split(pts):
    for (x,y),(u,v) in zip(pts,pts[1:]):
        stroke(x,y+1,u,v+1,iron[5]);stroke(x,y,u,v,black)
def breach(points):
    polyfill([(x,y+2) for x,y in points],rust[5])
    polyfill([(x,y+1) for x,y in points],iron[3])
    polyfill(points,black)

# Worn, vertically unwrapped metal beams. Bright salt and rust below the straps.
tile('spar',2,2,23,125)
for x in range(W):
    c=[0,2,6,2,1,3,4,4,4,5,4,4,4,4,4,3,3,2,1,5,2,2,0][x]
    rect(x,0,1,H,iron[c])
for j in (6,74,107):
    bevel(0,j,W,11,rust)
    for x in [4,16]:rivet(x,j+5,iron)
for x,y in [(1,32),(14,45),(10,5),(19,109),(4,70)]:
    stain(x,y,6,11,rust,4);drip(x,y,19)
tile('plank',29,2,20,125,rust[3])
for i in range(80):
    rect(rng.randrange(20),rng.randrange(113),rng.choice((1,1,2)),rng.randrange(4,22),rust[rng.choice([1,2,4,5])])
for x,k in ((0,1),(1,5),(2,4),(17,2),(18,1),(19,0)):rect(x,0,1,H,rust[k])
for y in [5,43,111]:
    bevel(0,y,W,10,iron)
    for x in [4,15]:rivet(x,y+5,iron)
split([(6,124),(6,102),(9,91),(8,73)])
tile('cable',53,2,12,125)
for j in range(H):
    for i in range(W):
        d=(j+i//2)%6
        k=[2,4,5,5,4,3,2,2,3,2,1,0][i]
        dot(i,j,iron[max(0,k-(d==0)*2+(d==2))])
tile('tooth',69,2,30,125,iron[3])
for x in [0,2,25,27]:
    rect(x,0,3,H,rust[5 if x in (0,25) else 1])
for j in range(0,125,10):
    bevel(4,j,21,9,iron)
    for x in [8,20]:rivet(x,j+4,rust)
for y in [13,25,82]:stain(16,y,12,7)
# Masonry cap, cracked dark basalt with a sunlit rim.
stone=ramp('1d151f 35202a 633535 8c4c3c ae6248 c78355 df9f66 f2ca89 fff3bc')
tile('stone',103,2,70,71,stone[1])
for j in range(5):
    x=-6-11*(j%2)
    while x<W:
        n=rng.randint(20,31)
        bevel(x,j*15,n,15,stone,rng.choice([3,4,4,5]))
        x+=n-1
patina(80,stone);split([(50,0),(47,16),(49,18),(41,25),(44,31),(41,40)])
tile('lamp',177,2,36,50,black)
for y in range(50):
    for x in range(36):
        d=max(abs(x-17.5)/18,abs(y-25)/27)
        k=next(n for t,n in ((.29,8),(.49,7),(.78,6),(.89,5),(.965,3),(1.2,1)) if d<t)
        dot(x,y,ramp('0b1627 102536 153742 1f484e 216465 30847a 4fcbb7 89f4d2 c3ffef')[k])
for x in [1,31]:rect(x,0,3,50,black);rect(x+1,0,1,50,gold[4])
for y in [0,42]:bevel(0,y,36,8,gold)
for y in (8,40):rect(0,y,36,2,iron[2])
tile('pennant',217,2,35,70,red[2])
for x in range(W):
    rect(x,0,1,H,red[3+round(cos(x*.55))])
for x in (1,32):rect(x,0,2,H,gold[5])
patina(53,rust)
for j in range(3):
    for k in range(4):
        stroke(6,20+j*10+k,17,12+j*10+k,gold[6]);stroke(17,12+j*10+k,28,20+j*10+k,gold[6])
for x in [2,9,23,29]:rect(x,60-(x%7),3,18,rust[1])
tile('sheave',103,77,85,85)
for y in range(H):
    for x in range(W):
        r=hypot(x-42,y-42);a=atan2(y-42,x-42)
        v=round(-1.45*sin(a+.6))
        p,k=(iron,1)
        if r>40:k=2+v
        elif r>37:p,k=gold,5+v
        elif r>33:p,k=teal,3+v
        elif r<7:p,k=iron,5+v
        elif r<12:p,k=gold,4+v
        elif abs(sin(a*5)*r)<9:p,k=teal,4+v
        elif abs(sin(a*5)*r)<15:p,k=iron,3
        dot(x,y,p[max(0,k)])
for j in range(10):rivet(42+34*cos(j*tau/10),42+34*sin(j*tau/10))
for x,y in ((18,13),(56,70),(62,54)):stain(x,y,10,7)
tile('hood',192,77,60,85,teal[3])
for x in range(W):
    rect(x,0,1,H,teal[4+round(1.35*cos(x*tau/30))])
for i in range(0,W,12):
    rect(i,0,2,H,teal[1]);rect(i+2,0,1,H,teal[6])
for y in (3,44,76):
    bevel(0,y,W,8,gold)
    for x in range(5,W,10):rivet(x,y+4)
for x,y in [(8,20),(25,75),(33,12),(47,55)]:stain(x,y,7,15);drip(x,y,23)
tile('rope',2,131,96,50)
for y in range(50):
    for x in range(96):
        k=[1,3,5,4,3,1][(x+y//7)%6]+round(1.5*sin(y*.25))
        dot(x,y,stone[max(0,k)])
for name,x,p in [('metal',2,iron),('copper',70,gold),('base',138,teal)]:
    tile(name,x,185,64,64,p[3])
    bevel(0,0,64,64,p,4)
    for i in [6,57]:
        for j in [6,57]:rivet(i,j,iron)
    for i in range(4):stain(rng.randrange(64),rng.randrange(64),rng.randint(3,9),rng.randint(4,10))
    patina(24)

tile('seal',206,166,46,82,iron[0])
bevel(0,0,46,82,gold,4);bevel(3,3,40,76,teal,2)
for i in range(3):
    for j in range(3):
        for k in (-1,1):
            stroke(23+2*k,56+j,23+k*(7+4*i),51-i*4+j,teal[j+3])
            stroke(24+k*(7+4*i),51-i*4+j,23+k*(4+4*i),53-i*4+j,teal[j+4])
for y in (7,74):
    for x in (7,38):rivet(x,y)
circle(23,29,18,iron[0]);circle(23,29,17,gold[4],16)
for r,k in [(11,8),(6,5)]:
    for i in range(k):
        x=round(23+r*sin(i*tau/k));y=round(29+r*cos(i*tau/k))
        circle(x,y,5,red[1]);circle(x,y-1,4,red[4]);circle(x-1,y-2,2,red[6])
circle(23,29,4,gold[1]);circle(22,28,3,gold[6])
for k in (-1,1):
    stroke(23,65,23+k*9,59,gold[5])
    stroke(23,66,23+k*9,60,gold[3])
    stroke(23,69,23+k*6,65,gold[5])
tile('dark',103,166,97,14,iron[1])
for y in [2,4,10]:rect(0,y,97,1,iron[4])
# Two pixels of bleed guard each island on the smaller mip levels.
for x,y,w,h in tiles.values():
    for j in range(-2,h+2):
        for i in range(-2,w+2):
            canvas[(y+j)*256+x+i]=canvas[(y+min(h-1,max(0,j)))*256+x+min(w-1,max(i,0))]
def chunk(k,data):
    return struct.pack('>I',len(data))+k+data+struct.pack('>I',zlib.crc32(k+data))
pixels=b''.join(b'\0'+b''.join(canvas[i:i+256]) for i in range(0,len(canvas),256))
art=out/'T_DH_Waterworks.png'
art.write_bytes(bytes.fromhex('89504e470d0a1a0a')+chunk(b'IHDR',struct.pack('>IIBBBBB',256,256,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(pixels,9))+chunk(b'IEND',b''))
# Each part maps onto a painted face or a continuous strip.
V,F,U=[],[],[]
def face(q,t,normal,uv=None):
    coords=[(0,1),(1,1),(1,0),(0,0)] if uv is None else uv
    assert len(q)==len(coords)
    q=list(map(Vector,q))
    if (q[1]-q[0]).cross(q[2]-q[0]).dot(Vector(normal))<0:q=q[::-1];coords=coords[::-1]
    X,Y,W,H=tiles[t]
    F.append(list(range(len(V),len(V)+len(q))))
    V.extend(q)
    U.extend([((X+.5+u*(W-1))/256,1-(Y+.5+v*(H-1))/256) for u,v in coords])
def box(x,y,z,w,l,h,side='dark',end=None,top=None):
    a,b=x-w/2,x+w/2;c,d=y-l/2,y+l/2;e,f=z-h/2,z+h/2
    for s in [-1,1]:
        i,j,k=(a,c,e) if s<0 else (b,d,f)
        face([(i,c,e),(i,d,e),(i,d,f),(i,c,f)],side,(s,0,0))
        face([(a,j,e),(b,j,e),(b,j,f),(a,j,f)],end or side,(0,s,0))
        face([(a,c,k),(b,c,k),(b,d,k),(a,d,k)],top or 'dark',(0,0,s))
def drum(axis,center,r,h,t,end,n=12,r2=None):
    # +Y cylinders start at the drill tip, +Z at stack foot.
    def p(i,j):
        a=tau*i/n
        radius=r if not j or r2 is None else r2
        co=radius*sin(a);si=radius*cos(a);d=(j-.5)*h
        return Vector(center)+Vector([(d,co,si),(co,d,si),(co,si,d)][axis])
    for i in range(n):
        q=[p(i,0),p(i+1,0),p(i+1,1),p(i,1)]
        norm=(q[0]+q[1]+q[2]+q[3])/4-Vector(center);norm[axis]=0
        a,b=i/n,(i+1)/n
        uv=[(a,1),(b,1),(b,0),(a,0)]
        if t=='rope':
            uv=[(0,a),(0,b),(1,b),(1,a)]
        face(q,t,norm,uv)
    for j in [0,1]:
        if axis==2 and end==('dark','opening') and j:continue
        normal=[0,0,0];normal[axis]=2*j-1
        face([p(i,j) for i in range(n)],end[j] if isinstance(end,tuple) else end,normal,
            [(.5+.5*sin(tau*i/n),.5-.5*cos(tau*i/n)) for i in range(n)])

def beam(start,end,d,t='spar',depth=None):
    u,v=Vector(start),Vector(end)
    i=len(V)
    box(0,0,0,d,d if depth is None else depth,(v-u).length,t,t,'metal')
    rot=(v-u).to_track_quat('Z','Y')
    for pos in V[i:]:pos.xyz=rot@pos+(v+u)*.5
def rope(a,b,dip,w):
    a=Vector(a);b=Vector(b)
    def at(j):return a.lerp(b,j/7)-Vector((0,0,4*dip*j*(7-j)/49))
    for j in range(7):beam(at(j),at(j+1),w,'cable')
def base(x,y,w):
    box(x,y,-.12,w,w,.99,'stone','stone','stone')
    box(x,y,.387,.91*w,.91*w,.13,'base','base','metal')

def wall(x,y,z,w,d,h):
    box(x,y,z,w,d,h,'stone','stone','stone')
def rim(x,y,z,w,d,h):
    box(x,y,z,w,d,h,'base','base','hood')
def pillar():
    wall(0,0,-.19,1.15,1.1,1.44)
    rim(0,0,.516,1.19,1.132,.205)
    wall(0,0,1.48,.96,.92,1.86)
    rim(0,0,2.443,1.1,1.094,.147)
    wall(0,0,2.644,1.19,1.15,.26)
    box(0,-.48,1.54,.78,.135,1.426,'copper','seal','metal')
    rim(0,0,2.833,.97,.94,.16)
    drum(2,(0,0,3.134),.244,.464,'lamp','copper',8)
    drum(2,(0,0,3.515),.412,.32,'hood','metal',8,.104)
def pump():
    # A drowned aqueduct valve house. Most surface detail lives on the atlas.
    for k in [-1,1]:
        x=2.1*k
        wall(x,.14,-.06,1.48,2.74,2.43)
        rim(x,.14,1.191,1.502,2.771,.21)
        wall(x,.14,2.67,1.237,2.43,2.86)
        wall(x,.14,4.85,1.212,2.38,1.602)
        rim(x,.14,5.724,1.438,2.51,.243)
        wall(x,.14,6.044,1.64,2.794,.416)
        if k==-1:wall(x,.14,6.45,1.266,2.23,.414)
        box(x,-1.091,3.239,.834,.209,1.538,'base','seal','metal')
        drum(2,(x,-1.426,1.731),.225,4.817,'hood','copper',10)
        for z in [.59,1.29,2.085,4.064]:
            drum(2,(x,-1.426,z),.284,.13,'copper','metal',10)
        drum(1,(x,-1.128,4.15),.221,.746,'hood','metal',10)
    wall(0,.406,.835,3.104,1.773,3.016)
    wall(0,.406,3.84,3.104,1.773,3.016)
    drum(1,(0,-.579,3.043),1.612,.295,'tooth','sheave',20)
    for n in range(11):
        a=n*pi/11+.015;b=(n+1)*pi/11-.015
        def points(y):return [(r*cos(u),y,3.043+r*sin(u))for u,r in [(a,1.45),(b,1.45),(b,1.865),(a,1.865)]]
        p,q=points(-1.12 if n!=5 else -1.227),points(-.283)
        face(p,'stone',(0,-1,0));face(q,'stone',(0,1,0))
        for t in range(4):
            i=(t+1)%4
            normal=Vector(p[i])-Vector(p[t])
            face([p[t],p[i],q[i],q[t]],'base',(-normal.z,0,normal.x))
    for x in [-1.438,1.438]:
        wall(x,-.864,1.4,.36,.52,3.288)
    drum(1,(0,-1.039,3.043),.928,.67,'base','sheave',20)
    drum(1,(0,-2.385,3.043),.624,2.515,'hood','copper',16)
    for y in [-1.394,-2.987,-3.582]:
        drum(1,(0,y,3.043),.712,.194,'copper','sheave',16)
    drum(2,(0,-3.589,2.492),.622,1.19,'hood','metal',16)
    drum(2,(0,-3.589,1.98),.704,.206,'base','sheave',16)
    rim(0,.297,5.402,3.58,2.314,.33)
    for x in [-1.19,-.42,.34]:wall(x,.188,5.756,.747,1.796,.386)
    for i in range(2):
        drum(2,(-2.33+.593*i,.012,6.86+i*.33),.206,1.51+i*.66,'hood','copper',10)
        drum(2,(-2.33+.593*i,.012,7.617+i*.66),.257,.148,'base','metal',10)
def abutment():
    wall(0,0,-.232,3.49,1.14,1.672)
    wall(-.341,0,1.048,2.742,1.06,.946)
    wall(-.937,0,1.771,1.532,1.01,.523)
    rim(-.937,0,2.118,1.756,1.125,.199)
    drum(0,(0,-.582,.614),.236,3.632,'hood','sheave',10)
    for x in [-1.682,.544,1.657]:drum(0,(x,-.582,.614),.287,.156,'copper','sheave',10)
def spout():
    wall(0,0,-.238,1.43,1.52,1.28)
    drum(2,(0,0,.408),.495,1.03,'hood','metal',12)
    drum(2,(0,0,.88),.57,.146,'copper','metal',12)
    drum(2,(0,0,1.134),.444,.482,'base','sheave',12)
    drum(1,(0,-.424,1.36),.407,1.314,'hood','metal',12)
    drum(1,(0,-1.112,1.36),.474,.148,'copper','sheave',12)
mat=bpy.data.materials.new('M_DH_Waterworks')
mat.use_nodes=True
nodes=mat.node_tree.nodes
t=nodes.new('ShaderNodeTexImage')
t.image=bpy.data.images.load(str(art));t.image.pack()
t.interpolation='Closest';t.location=(-390,100)
p=nodes.get('Principled BSDF')
mat.node_tree.links.new(t.outputs[0],p.inputs['Base Color'])
p.inputs['Metallic'].default_value=.14
p.inputs['Roughness'].default_value=.79
p.inputs['Specular IOR Level'].default_value=.12

def export(name,generate,pos):
    V.clear();U.clear();F.clear()
    generate()
    mesh=bpy.data.meshes.new('SM_DH_'+name)
    mesh.from_pydata(V,[],F)
    mesh.materials.append(mat)
    mesh.update()
    uv=mesh.uv_layers.new(name='Atlas')
    assert len(U)==len(uv.data)
    for i,coord in enumerate(U):uv.data[i].uv=coord
    obj=bpy.data.objects.new(mesh.name,mesh)
    scene.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.remove_doubles(threshold=.00001)
    bpy.ops.mesh.quads_convert_to_tris(quad_method='BEAUTY',ngon_method='BEAUTY')
    bpy.ops.object.mode_set(mode='OBJECT')
    mesh.uv_layers.new(name='Lightmap',do_init=False)
    mesh.uv_layers.active_index=1
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(66),island_margin=.0012)
    bpy.ops.object.mode_set(mode='OBJECT')
    mesh.uv_layers.active_index=0
    mesh.uv_layers[0].active_render=True
    bpy.context.view_layer.update()
    print(name,list(obj.dimensions),len(mesh.polygons),flush=True)
    bpy.ops.export_scene.fbx(filepath=str(out/(mesh.name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=True,add_leaf_bones=False)
    
    obj.location=pos
    return obj

export('Sluice',pump,(1.71,1.86,0))
export('RosePillar',pillar,(-3.37,-1.08,0))
export('BrokenPier',abutment,(-2.981,1.506,-.192))
obj=export('Outlet',spout,(-.502,-1.619,0))
def aim(o):o.rotation_euler=(Vector((.21,0,3.63))-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(7.8,-18.5,7.9))
cam=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=18.5
aim(cam)
scene.camera=cam
scene.world=bpy.data.worlds.new('Night')
scene.world.color=(.065,.071,.104)
for loc,color,power in [((2,-4,6),(1,.79,.56),1420),((4,4,4),(.54,.74,1),1060),((-4,2,5),(1,.61,.33),1280)]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    l=bpy.context.object
    l.data.color=color
    l.data.size=4
    l.data.energy=power
    aim(l)
bpy.ops.mesh.primitive_plane_add(size=120,location=(0,0,-.036))
floor=bpy.context.object
dark=bpy.data.materials.new('Backdrop')
dark.use_nodes=True
dark.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.16,.064,.044,1)
floor.data.materials.append(dark)
scene.render.engine='CYCLES'
scene.cycles.samples=8
scene.cycles.use_denoising=True
scene.render.resolution_x=1000
scene.render.resolution_y=600
scene.render.resolution_percentage=100
scene.render.filepath=str(out/'Waterworks.png')
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.context.view_layer.objects.active=obj
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Waterworks.blend'))
bpy.ops.render.render(write_still=True)

