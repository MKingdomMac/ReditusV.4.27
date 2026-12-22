# Original multiplane background, with broken arched viaduct and distant towers.
import bpy as b, random as r, math as m, os
from pathlib import Path
out=Path(__file__).resolve().parent
cache=Path(os.getenv('GAMACIA_TMP',str(out/'cache')))/'sky'
cache.mkdir(exist_ok=True,parents=True)
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=1
s.cycles.use_denoising=False
s.cycles.max_bounces=0
s.render.use_persistent_data=True
s.render.film_transparent=True
s.render.fps=12
s.render.resolution_percentage=100
s.render.resolution_x=768
s.render.resolution_y=432
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGBA'
s.view_settings.view_transform='Standard'
s.frame_start=1
s.frame_end=60
s.render.filepath=str(cache/'v')
b.ops.object.camera_add()
cam=s.camera=b.context.object
cam.data.lens=37
cam.data.clip_end=300
for f,x,y,z,tilt,roll in [(1,-2,-12,7,98,-6),(16,0,-10,7.3,100,-4),(17,2,-10,7.3,98,3),(30,2,-10,7.3,97,3),(31,4,-9,7.8,99,6),(40,3,-9.7,8.1,103,4),(60,.5,-11,8.5,104,1)]:
    cam.location=x,y,z
    cam.rotation_euler=(m.radians(tilt),m.radians(roll),0)
    for prop in ('location','rotation_euler'):cam.keyframe_insert(prop,frame=f)
r.seed(71)
def mat(c):
    a=b.data.materials.new(c)
    a.use_nodes=True
    ns=a.node_tree.nodes
    em=ns.new("ShaderNodeEmission")
    em.inputs[0].default_value=[(int(c[i:i+2],16)/255)**2.2 for i in range(0,6,2)]+[1.]
    a.node_tree.links.new(em.outputs[0],ns['Material Output'].inputs[0])
    return a
def layer(c):
    global vs,fs,ms,cs
    vs,fs,ms=[],[],[]
    cs=[mat(x) for x in c.split()]
def build(name):
    me=b.data.meshes.new(name)
    me.from_pydata(vs,[],fs)
    for a in cs: me.materials.append(a)
    for p,i in zip(me.polygons,ms):p.material_index=i
    ob=b.data.objects.new(name,me)
    s.collection.objects.link(ob)
def shape(poly,y,d):
    k=len(vs)
    n=len(poly)
    vs.extend([(x,y+e,z) for e in (0,d) for x,z in poly])
    fs.extend([list(range(k,k+n)),list(range(k+n,k+2*n))])
    ms.extend([0,0])
    for i in range(n):
        a=k+i
        q=k+(i+1)%n
        fs.append((a,q,q+n,a+n))
        ms.append(2 if vs[q][0]<vs[a][0] else 1)
def block(x,y,z,w,d,h,tip=1):
    shape([(x-w/2,z),(x+w/2,z),(x+w*tip/2,z+h),(x-w*tip/2,z+h)],y,d)
for i,(y,c) in enumerate([(80,'e69177 f8b77c ffc37b'),(48,'bf6673 ffaa6c ffb973'),(26,'834764 c45f62 ff9c62')]):
    layer(c)
    for j in range(74):
        x=r.uniform(-.65,.65)*y
        h=r.uniform(5,13)+(.11+abs(x/y)*.28)*y
        w=r.uniform(.75,3.1)
        yy=y+r.random()*6
        block(x,yy,-1,w,2,h)
        if r.random()<.43:
            block(x,yy-.1,h-1.9,w+.3,2,.6)
            block(x,yy,h-1,w,2,w*1.25,.2)
            block(x,yy,h+w*1.25-1,.14,1,r.uniform(1,4),.05)
        if r.random()<.21:
            for a in [-1,1]:
                block(x+a*w*.43,yy-.3,h-7,.4,2,7,.7)
    build("High city %02d"%i)
layer("472942 984956 ee8962")
for x in (-18,-12,-6,0,6,12,18):
    y=12
    h=12.45
    block(x,y,0,1.25,1.7,h,.8)
    for a in (-1,1):block(x+.52*a,y-.1,0,.32,2,h-1.2,.6)
    for z,w,d in [(h-2.6,1.5,.27),(h-.9,1.8,.32),(h-.47,1.55,.45),(h,2,.14)]:
        block(x,y-.3,z,w,2.3,d)
    if x in (-6,0):continue
    for j in range(20):
        pts=[]
        for a in (j,j+1):
            u=m.pi*a/20
            pts.append((x+3-2.55*m.cos(u),h+2.5*m.sin(u)))
        shape(pts+[(pts[1][0],h+3),(pts[0][0],h+3)],y,1.8)
    block(x+3,y-.18,h+3,6.05,2.16,.38)
    for j in range(14):
        block(x+j*.437,y+.25,h+3.38,.27,1,.42+r.uniform(-.3,.42))
build("Fractured aqueduct")
layer('311d36 74405a f28062')
for x,z in [(-7,14),(-5.9,10.4),(8.8,12)]:
    block(x,4,0,1.64,1.6,z,.79)
    for j in range(6):block(x+r.uniform(-.62,.62),4+r.random(),z,.22,.46,r.random()*1.5)
    for j in range(4):block(x,3.95,z-j*.39-1.2,1.95-.1*j,2,.21)
build('Near piers')
b.ops.wm.save_as_mainfile(filepath=str(out/'LastLight.blend'))
b.ops.render.render(animation=True)

