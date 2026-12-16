"""The lost cableway in QuickSand. Run in Blender 5 in background mode.
All four meshes share this original 256px atlas and a ground-level pivot.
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
stone=ramp('161321 28202b 40303a 56434a 795858 966c5c c99470 e4bb8e f5d9b3')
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
tile('mark',206,166,46,82,iron[1])
for x in range(46):
    for y in range(82):dot(x,y,gold[5] if (x+y)%22<10 else iron[2])
for i in range(6):stain(rng.randrange(45),rng.randrange(82),6,8)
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
art=out/'T_QS_Cableway.png'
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
def beacon():
    base(0,0,.93)
    for a in (0,pi*.667,pi*1.333):
        x=sin(a);y=cos(a)
        beam((.49*x,.49*y,.28),(.125*x,.125*y,1.67),.102,'plank')
    drum(2,(0,0,1.534),.34,.197,'hood','metal',8)
    drum(2,(0,0,1.938),.274,.658,'lamp','metal',6,.201)
    drum(2,(0,0,2.313),.361,.211,'hood','copper',8,.106)
    drum(2,(0,0,2.483),.062,.184,'spar','metal',6)
def winch():
    box(0,0,-.213,2.493,1.42,1.025,'stone','stone','stone')
    box(0,0,.342,2.364,1.32,.128,'base','base','metal')
    for s in (-1,1):
        x=.813*s
        for d in [-1,1]:beam((x,d*.46,.342),(x,0,1.194),.215,'spar')
        drum(0,(x,0,1.119),.672,.167,'tooth','sheave',16)
    drum(0,(0,0,1.119),.445,1.503,'rope','metal',14)
    drum(0,(1.002,0,1.119),.163,.307,'hood','copper',8)
    beam((1.116,0,1.119),(1.116,.431,1.183),.096,'spar')
    drum(0,(1.244,.431,1.183),.055,.312,'plank','metal',8)
    rope((0,-.38,1.294),(.362,-2.314,-.196),.235,.117)
def marker():
    base(0,0,.618)
    beam((0,0,.25),(.17,0,2.17),.143,'plank')
    beam((-.144,0,2.046),(1.08,.02,1.94),.094,'spar')
    i=len(V)
    box(.648,0,1.417,.724,.042,1.077,'cable','pennant','cable')
    for p in V[i:]:
        if p.z<1.4:p.x+=.132;p.y+=.239;p.z+=.23*(p.x-.563)
def derrick():
    # Failed ore tramway. A leaning trestle and a sheave with a missing quadrant.
    for s in (-1,1):
        for d in (-1,1):
            base(s*1.45,d*1.06,1.02)
            beam((s*1.45,d*1.06,.278),(s*.635,d*.542,5.107),.276)
        for j in range(2):
            lo=.472+2.206*j;hi=lo+2.206
            x=1.414-.384*j;y=1.04-.239*j
            beam((-x,s*y,lo),(x-.373,s*(y-.24),hi),.166,'plank')
            if s==1 or j==1:beam((x,s*y,lo),(.373-x,s*(y-.24),hi),.166)
            beam((s*x,-y,lo),(s*(x-.373),y-.24,hi),.161)
            beam((s*x,y,lo),(s*(x-.373),.24-y,hi),.136,'plank')
            box(0,s*y,lo,2*x+.3,.263,.192,'base','dark')
        beam((s*.78,.615,4.269),(s*.342,.602,6.888),.241,'mark')
    box(0,0,5.066,2.195,2.076,.261,'hood','base','metal')
    drum(1,(0,0,6.715),.282,2.52,'cable','metal')
    drum(1,(0,-.924,6.715),.743,.634,'hood','sheave',14)
    def rim(i,r,y):return (r*cos(i*tau/24),y,6.715+r*sin(i*tau/24))
    for j in range(24):
        if j in (1,2,3):continue
        for y in (-1.182,-.694):
            beam(rim(j,2.045,y),rim(j+1,2.045,y),.202,'tooth')
        if j%2==0:
            beam(rim(j,2.04,-1.194),rim(j,2.04,-.683),.145,'spar')
            beam(rim(j,.512,-.943),rim(j,2.045,-.943),.185,'spar',.226)
    rope(rim(11,2.079,-.944),(-2.113,-1.236,.631),.41,.079)
    rope(rim(19,2.019,-.944),(.688,-1.543,2.86),.148,.074)
    rope(rim(4,2.06,-.96),(1.84,-1.297,5.79),.283,.069)
def wreck():
    derrick()
    for p in V:
        x,z=p.x,p.z
        p.x=x*cos(.78)+z*sin(.78)-2.35
        p.z=z*cos(.78)-x*sin(.78)
        p.y+=z*.054
    for s in (-1,1):
        beam((-1.43,s*1.27,-.46),(-1.161,s*.822,2.416),.265,'plank')
        beam((-1.161,s*.822,2.416),(.25,s*.821,.177),.223,'spar')
mat=bpy.data.materials.new('M_QS_Cableway')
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
    mesh=bpy.data.meshes.new('SM_QS_'+name)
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
wheel=export("BrokenSheave",wreck,(1.73,2.0,-.59))
post=export("WindFlag",marker,(-3.26,-.65,0))
reel=export("Winch",winch,(-.86,-1.35,0))
obj=export("Waylight",beacon,(-4.81,-.23,0))
def aim(o):o.rotation_euler=(Vector((.21,0,2.92))-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(5.4,-18.5,7.9))
cam=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=16.75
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
scene.cycles.samples=4
scene.cycles.use_denoising=True
scene.render.resolution_x=1000
scene.render.resolution_y=600
scene.render.resolution_percentage=100
scene.render.filepath=str(out/'Cableway.png')
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.context.view_layer.objects.active=obj
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Cableway.blend'))
bpy.ops.render.render(write_still=True)

