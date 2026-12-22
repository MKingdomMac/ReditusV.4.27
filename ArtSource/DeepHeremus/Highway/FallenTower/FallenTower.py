"""Build one collapsed Magicia high-rise. Blender 5.2, background only.
Metres. +Y points to the end of the spire in Blender. The local horizontal plane
is at 1060 cm in UE. Dune.json is a 1 m survey, local x=-8..12 and y=-25..26.
"""
from pathlib import Path
import bpy, math, json, random, sys
from math import sin,cos,pi,radians,floor
from mathutils import Vector as V,Euler
if not bpy.app.background:raise RuntimeError('Run in a fresh background Blender process')
bpy.ops.wm.read_factory_settings(use_empty=True)
root=Path(__file__).resolve().parent
atlas=root.parents[1]/'MagiciaTower'
tiles=json.loads((atlas/'Islands.json').read_text())
heights=json.loads((root/'Dune.json').read_text())
rng=random.Random(4809)
rand=rng.uniform; choose=rng.choice
verts=[];faces=[];uv=[]
X,Y,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
def ground(x,y):
    u=max(0,min(19.99,x+8));v=max(0,min(50.99,y+25))
    i=floor(u);j=floor(v)
    def row(k):return (1-u+i)*heights[k][i]+(u-i)*heights[k][i+1]
    return (1-v+j)*row(j)+(v-j)*row(j+1)
def face(pts,t,coords=None):
    x,y,w,h=tiles[t]
    if coords is None:coords=[(0,1),(1,1),(1,0),(0,0)]
    assert len(pts)==len(coords)
    faces.append(tuple(range(len(verts),len(verts)+len(pts))))
    verts.extend(tuple(p)for p in pts)
    uv.extend([((x+.75+(w-1.5)*u)/512,1-(y+.75+(h-1.5)*v)/512)for u,v in coords])
def box(p,d,t='terra',lid=None,side=None,a=(0,0,0),cap=None):
    mat=Euler(tuple(radians(n)for n in a)).to_matrix()
    A,B,C=[mat@k*s*.5 for k,s in zip((X,Y,Z),d)]
    for n,u,v,tex in [(C,A,B,lid or t),(-C,-A,B,'dark'),(-A,-B,C,side or t),(A,B,C,side or t),(-B,A,C,cap or t),(B,-A,C,t)]:
        q=V(p)+n;face([q-u-v,q+u-v,q+u+v,q-u+v],tex)
def rod(a,b,r,t='steel',n=5):
    a=V(a);b=V(b);d=(b-a).normalized();u=d.orthogonal().normalized();v=d.cross(u)
    points=[(cos(2*pi*i/n)*u+sin(2*pi*i/n)*v)*r for i in range(n)]
    for i in range(n):
        e,f=points[i-1],points[i];face([a+e,b+e,b+f,a+f],t)
    coords=[(.5+.45*cos(2*pi*i/n),.5+.45*sin(2*pi*i/n)) for i in range(n)]
    for p in (a,b):face([p+e for e in points],'dark',coords)
def seam(ps,r,t='steel',n=5):
    for a,b in zip(ps,ps[1:]):rod(a,b,r,t,n)
def bay(broken=False):return 'bay'+str(rng.randrange(4,8) if broken or rng.random()<.43 else rng.randrange(4))
def fractured(p,size,angles,skin='sandstone',edge='terra',chips=.16):
    # Broken, splayed perimeter with independent cut edges and one original face.
    w,l,h=size
    mat=Euler([radians(a)for a in angles]).to_matrix()
    cuts=[rand(.05,1)*chips for _ in range(8)]
    a,b,c,d,e,f,g,j=cuts
    perimeter=[(a,0),(1-b,0),(1,c),(1,1-d),(1-e,1),(f,1),(0,1-g),(0,j)]
    loops=[]
    for z in (-1,1):
        shape=[]
        for u,v in perimeter:
            stretch=1 if z==1 else rand(.77,1.09)
            shape.append(V(p)+mat@V(((u-.5)*w*stretch,(v-.5)*l*stretch,z*.5*h)))
        loops.append(shape)
        face(shape,skin if z==1 else 'dark',[(u,1-v)for u,v in perimeter])
    for i in range(8):
        face([loops[0][i-1],loops[0][i],loops[1][i],loops[1][i-1]],edge if i%2 else 'terra')
def rubble(x,y,z,r,h):
    # Angular blocks with a partially buried bottom and tilted top plane.
    n=rng.choice([4,5,6]);tt=rand(0,pi);a=rand(.5,1.18);tilt=rand(-.35,.35)
    ring=[(cos(tt+i*2*pi/n)*rand(.66,1.24),sin(tt+i*2*pi/n)*rand(.74,1.17))for i in range(n)]
    top=[(x+r*u*rand(.46,.85),y+a*r*v*rand(.5,.96),z+h*(1+tilt*u))for u,v in ring]
    bot=[(x+r*u,y+a*r*v,z-max(.22,h*.66))for u,v in ring]
    edge=choose(['terra','dark','terra','sandstone'])
    tex=[(.5+u*.39,.5+v*.4)for u,v in ring]
    face(top,choose(['dust','terra','sandstone','sandstone']),tex);face(bot,'dark',tex)
    for j in range(n):face([bot[j-1],bot[j],top[j],top[j-1]],edge)
# Five courses of the outer shaft. The centre bays stop at different floor lines
# to expose a hollow cut and sheared floor plates under the painted facade.
def H(x,y):return 5.35-.115*y+.056*x
def shell(x,y,w,l,h,t,top=None,side=None,cap=None):
    box((x,y,H(x,y)+h),(w,l,t),'terra',top,side,(-6.55,-3.18,0),cap)
def cross(y,w,z,h,tex):
    box((0,y,H(0,y)+z),(w,.26,h),tex,tex,tex,(-6.55,-3.18,0))
    for s in (-1,1):
        box((s*(w/2-.065),y,(H(s*w*.5,y)-1.8)/2),(.24,.29,H(s*w*.5,y)+1.9),tex)
# Dark, recessed elevator core and open floor breaks.
box((.24,6.46,.48),(6.8,14.7,6.23),'dark','dark',a=(-6.55,-3.18,0))
box((0,9,-.65),(10.66,6.4,3.12),'dark')
for i in range(6):
    y=.10+2.48*i
    if i<3:
        x=[1.5,-.86,.38][i];w=[6.5,8.1,9.43][i];d=[1.29,.8,.33][i]
        fractured((x,y,H(x,y)/2-1.1),(w,.58,H(x,y)+2.1-d),(6-i*3,-8+i*3,-3+i*2),'dust','dark',.25)
        for a in [-3.2,0,3.1]:
            box((a,y+1.2,H(a,y)-1.9),(3.15,2.6,.24),'terra','dark',a=(-7,-4,0))
    else:
        box((0,y,H(0,y)*.45-1.05),(10.9,.34,H(0,y)+2.02),'terra','sandstone',a=(0,-3.18,0),cap='dark')
    if 0<i<5:cross(y,11.25,-.15,.29,'trim' if i==4 else 'steel')
for j in range(4):
    x=-4.05+2.7*j
    for i in range([2,1,0,1][j],5):
        y=1.34+i*2.48
        shell(x,y,2.704,2.51,-.18,.36,bay(i<3),cap='sandstone')
    level=(2,1,0,1)[j]*2.48+.1
    if j!=3:
        fractured((x,level-.43,H(x,level)-.37),(2.6,1.64,.36),(17,rand(-13,9),rand(-12,9)),bay(True),'sandstone',.36)
for s in (-1,1):
    for i in range(1 if s>0 else 2,5):
        y=1.34+2.48*i
        for layer in range(3):
            x=s*5.35
            z=H(x,y)-1.18-2.3*layer
            if layer==0 and s>0 and i==1:continue
            box((x,y,z),(.26,2.51,2.31),'terra','dust',bay(i<3),(-6.55,0,0))
        box((s*5.54,y,H(x,y)-2.30),(.32,2.50,.28),'trim',a=(-6.55,0,0))
    for i in (1,2,3,4):
        y=.1+2.48*i
        x=5.49*s
        box((x,y,H(x,y)*.5-.8),(.46,.52,H(x,y)+1.75),'terra','dust','reed1',cap='reed3')
# Chipped flutes run in the former vertical direction.
for i,(x,start) in enumerate([(-5.36,4.85),(-2.7,2.37),(0,-1.56),(2.70,.14),(5.36,2.4)]):
    end=12.75
    for n in range(2):
        y=start+(n+.5)*(end-start)/2
        shell(x,y,.58 if i%2==0 else .42,(end-start)*.505,.12,.49,'reed'+str(i%4),'steel','dust')
    if i%2==0:shell(x-.18,(start+end)/2,.14,end-start,.41,.12,'trim')
    for j in range(2):
        seam([(x+j*.21,start,H(x,start)),(x+j*.24,start-.51,H(x,start)-.28),
              (x+j*.22+rand(-.6,.6),start-rand(.75,1.35),H(x,start)-rand(.3,1.45))],.039,'steel')
# Stepped crown, fallen finial and an intact but unlit gilt sunburst.
cross(12.52,11.58,.16,.56,'trim')
for j in range(4):
    x=(j-1.5)*2.24
    shell(x,13.84,2.25,2.42,-.5,.45,bay(j==3))
    box((x,13.94,.03),(2.21,2.86,6.25),'dark','terra',bay(True),(-6.5,0,0))
for x in (-4.42,-2.23,0,2.23,4.42):shell(x,13.91,.50,2.62,-.09,.47,'reed0')
cross(15.07,9.48,-.12,.52,'trim')
for i in range(-4,5):
    x=.965*i
    end=20.7-abs(i)*.94
    start=15.08
    if i==4:end-=.63
    z=H(x,(start+end)/2)-.77
    box((x,(start+end)/2,z-2.36),(.966,end-start,4.63),'terra','dark','reed1',(-6.55,-3.18,0))
    xl=x-.482;xr=x+.482
    face([(u,v,H(u,v)-.72)for u,v in [(xl,start),(xr,start),(xr,end),(xl,end)]],'fan',
         [((i+4)/9,1),((i+5)/9,1),((i+5)/9,(20.7-end)/5.62),((i+4)/9,(20.7-end)/5.62)])
    shell(x,end,.99,.28,-.69,.23,'trim','trim')
    if i:
        shell(x+.41*(1 if i>0 else -1),(start+end)/2,.12,end-start,-.71,.18,'trim')
shell(0,17.97,.69,5.85,-.45,.62,'reed2')
shell(0,18.24,.22,6.86,-.12,.22,'trim')
seam([(0,20,2.02),(-.1,21.48,1.6),(-.62,22.4,.93),(-1.47,23.43,.35)],.135,'steel',7)
# A snapped pipe and fallen, buckled bracing make the fracture read from overhead.
seam([(-4.66,12.28,4.04),(-4.72,5.43,4.96),(-4.65,4.96,5.01),(-4.29,4.6,4.99),
      (-4.11,2.69,4.71),(-4.46,2.25,4.30),(-5.37,1.53,3.47)],.21,'pipe',8)
for y in (6.0,8.2,10.7):rod((-4.7,y,H(-4.7,y)+.24),(-4.7,y+.21,H(-4.7,y)+.23),.27,'trim',8)
for i in range(5):
    x=-5.02+i*1.88; y=(4.66,3.2,1.48,.18,2)[i]
    z=H(x,y)-.37
    seam([(x,y,z),(x-.2,y-1.66,z-.55),(x+rand(-1.36,1.36),y-3.41,z-rand(1.41,2.61))],.12,'steel',4)
    seam([(x+.35,y,z-.36),(x+.47,y-1.52,z-1.43),(x-.1,y-2.2,z-2.15)],.052,'cable',4)


# The lower half has pancaked into the dune. A rubble core follows local grade,
# tapering out at the toe. Larger recognisable elements sit on the broken mass.
def pile(x,y):
    shoulder=max(0,1-abs(x-.85-.065*y)/7.05)
    return max(0,min(1,(y+23)/11,(3.2-y)/6.8))*(.69+2.25*shoulder)
for i in range(10):
    y=-.35-2.16*i
    x=.37+.64*sin(i)
    z=ground(x,y)
    h=pile(x,y)
    fractured((x,y,z+h*.18),(8.86-i*.32,4.09,1.04*h+.17),
              (rand(5,17),rand(-10,9),rand(-9,9)),'terra','dark',.35)
# Staggered, leaning slices of the collapsed floors at the neck.
for i in range(6):
    y=1.6-i*1.37
    w=rand(7.3,10.1)
    z=ground(.3,y)+3.12-i*.18
    fractured((.12+rand(-.6,.7),y,z),(w,4.68,.44),
              (65-i*6,rand(-11,10),rand(-13,11)),'sandstone' if i%3 else 'terra','dark',.31)
    for s in (-1,1):
        v=V((.5+s*rand(2.2,3.6),y,z+.21))
        d=V((rand(-.73,.72),rand(-.9,.74),rand(.81,1.4)))
        seam([v,v+d*.62,v+d,V(v+d)+V((s*.49,-.47,-.02))],.063,'steel',4)
# Fractured wall rafts, ribs and partial window frames.
for x,y,w,l,angles,typ in [
 (-2.8,-3.2,4.25,3.12,(18,-16,-11),'bay6'),
 (3.11,-4.41,4.86,3.07,(41,22,9),'bay5'),
 (-2.2,-7.6,6.35,2.81,(27,9,17),'sandstone'),
 (1.76,-9.47,4.8,4.19,(19,-13,29),'bay7'),
 (4.09,-11.7,3.12,5.7,(18,14,38),'reed3'),
 (-2.35,-13.14,5.02,3.39,(22,12,-30),'bay4'),
 (1.38,-15.57,4.25,2.47,(7,-17,-11),'terra'),
 (-1.35,-18.08,4.31,2.96,(7,21,-11),'bay6'),
 (3.59,-18.95,3.07,2.51,(-4,13,26),'terra')]:
    z=ground(x,y)+pile(x,y)+.23
    fractured((x,y,z),(w,l,.69),angles,typ,'terra',.31)
    rot=Euler([radians(k) for k in angles]).to_matrix()
    if typ.startswith('bay'):
        for u in [-.43,.43]:
            box(V((x,y,z))+rot@V((w*u,0,.39)),(.34,l*.81,.31),'terra','reed1','steel',angles)
    elif typ=='sandstone':
        box(V((x,y,z))+rot@V((0,0,.41)),(w*.81,.39,.25),'terra','trim','steel',angles)
for x,y,a,l in [(-3.9,-4.9,15,5.1),(5.3,-8.1,-29,5.57),(-2.15,-10.91,-51,5.28),
                (1.34,-12.2,46,4.89),(2.1,-16.43,-71,5.62),(-1.7,-19.68,71,3.43),
                (6.4,-3.1,-17,4.81),(5.92,3.8,23,4.68)]:
    z=ground(x,y)+pile(x,y)+.37
    angles=(rand(8,18),rand(-32,35),a)
    rot=Euler([radians(k) for k in angles]).to_matrix()
    box((x,y,z),(.89,l,.91),'sandstone','reed1','reed3',angles)
    box(V((x,y,z))+rot@V((0,l*.37,0)),(1.09,.37,1.08),'steel','trim','trim',angles)
    start=V((x,y,z))+rot@V((0,l*.46,0))
    for k in [-.26,.26]:
        seam([start,start+rot@V((k,.62,.1)),start+rot@V((k*1.5,1.14,-.23))],.052,'steel')
# Mangled truss, exposed water main and a loop of cable.
for i in (0,1):
    y=-7.74-i*1.26
    seam([(-3.51,y,1.54),(-1.1,y,2.1),(2.6,y-.87,1.04),(5.4,y,-.53)],.14,'steel',4)
    for j in range(3):
        x=j*1.7-1.7
        rod((x,y,2.03-.27*j),(x+.8,y-.78,1.71-.37*j),.095,'steel',4)
seam([(4.87,4.93,1.86),(5.44,1.41,2.98),(6.4,-1.65,1.63),(5.25,-3.84,1.36),(5.87,-6.72,.57),(4.2,-7.69,-.11)],.26,'pipe',7)
seam([(4.48,3.25,4.92),(5.82,2.68,3.35),(6.54,1.43,1.25),(6.39,.04,.91),(5.54,-2.19,2.1)],.09,'cable',5)
# Main blocks, falling away to smaller chips. Avoid the highway side of the survey.
for i in range(111):
    y=rand(-22.3,1.27)
    x=rand(-4.87,min(6.81,5.82+(y+17)*.1))
    h=pile(x,y)
    r=rand(.32,1.31) * min(1,(y+26)/7)
    if x<0:r=min(r,(x+6.14)*.76)
    rubble(x,y,ground(x,y)+h*rand(.27,.6)-.09,r,rand(.49,1.23)*r)
# Drop loose blocks onto the actual broken faces, including the edge of the shaft.
from mathutils.bvhtree import BVHTree
def surface():
    return BVHTree.FromPolygons(verts,faces)
def support(x,y):
    p=tree.ray_cast(V((x,y,12)),V((0,0,-1)),28)[0]
    return max(p.z if p else -12,ground(x,y))
tree=surface()
for i in range(176):
    y=rand(-21.65,1.4)
    x=rand(-4.65,5.48)
    if -8<y<-2 and -.65<x<1.35:continue
    r=rand(.24,.98) if i<118 else rand(.45,1.22)
    z=support(x,y)
    rubble(x,y,z-.16*r,r,rand(.56,1.14)*r)
tree=surface()
for i in range(195):
    x=rand(-5.81,8.44);y=rand(-23.1,4.4)
    if i<38:x=rand(5.35,7.9);y=rand(.01,13.4)
    r=rand(.13,.67)
    if y<-19:r*=.68
    if x<-5.3:r*=.63
    z=support(x,y)
    rubble(x,y,z-.041,r,r*rand(.42,1.19))
for i in range(25):
    x=rand(-4.96,7.1);y=rand(-21.03,-.27)
    z=support(x,y)-.11
    fractured((x,y,z),(rand(.98,2.56),rand(.88,2.08),rand(.31,.86)),(rand(-30,30),rand(-18,18),rand(-86,86)),choose(['terra','sandstone','dust']),'terra',.41)
# Recognisable broken sections of the once continuous street facade.
tree=surface()
for x,y,theta in [(-2.7,-6.2,34),(3.6,-11.72,-24),(-.4,-15.2,-27)]:
    z=support(x,y)
    ar=(24,8,theta);mat=Euler([radians(a)for a in ar]).to_matrix()
    fractured((x,y,z-.11),(3.42,2.77,.52),ar,'bay7','sandstone',.29)
    for side in (-1.42,1.42):
        box(V((x,y,z))+mat@V((side,0,.18)),(.31,2.7,.43),'terra','reed1','steel',ar)
for x,y in [(-4.18,-2.53),(1.4,-9.8),(-2.56,-12.52),(2.94,-16.96),(-1,-17.91)]:
    z=support(x,y)
    k=rand(-1,1)
    seam([(x,y,z-.32),(x+.16,y-.27,z+.44),(x+k,y-1,z+.91),(x+1.43*k,y-1.52,z+.65)],.089,'steel',4)
name='SM_DH_FallenTower'
mesh=bpy.data.meshes.new(name);mesh.from_pydata(verts,[],faces);mesh.update()
layer=mesh.uv_layers.new(name='Magicia')
for l in mesh.loops:layer.data[l.index].uv=uv[l.vertex_index]
obj=bpy.data.objects.new(name,mesh);sc=bpy.context.scene;sc.collection.objects.link(obj)
obj.select_set(True);bpy.context.view_layer.objects.active=obj
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.mesh.remove_doubles(threshold=.00003)
bpy.ops.mesh.quads_convert_to_tris(quad_method='BEAUTY',ngon_method='BEAUTY')
bpy.ops.mesh.normals_make_consistent(inside=False);bpy.ops.object.mode_set(mode='OBJECT')
mesh.update();assert not mesh.validate(verbose=True)
coords=[p.co for p in mesh.vertices]
print('FALL',len(mesh.polygons),'triangles',list(obj.dimensions),[(min(p[k] for p in coords),max(p[k]for p in coords)) for k in range(3)])
# Low convex collision only over the masses. Empty margins and small chips do not snag the player.
coll=[]
for i,(x,y,z,w,l,h,pitch) in enumerate([(0,6.5,.90,10.74,12.8,7.65,-6.54),(0,15.4,.26,8.2,5.8,5.93,-6.54),
    (0,19.06,-.46,3.94,2.74,4.95,-6.54),(.16,-3.14,1,9.3,6.6,4.69,11),(.43,-9.51,-1.31,8.84,7.28,3.62,18),
    (-.04,-16.18,-3.96,6.85,6.13,2.8,6)]):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,z))
    hull=bpy.context.object;coll.append(hull);hull.name='UCX_'+name+'_%02d'%i
    hull.dimensions=(w,l,h)
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    hull.rotation_euler.x=radians(pitch);hull.hide_render=True
bpy.ops.object.select_all(action='DESELECT')
for o in [obj]+coll:o.select_set(True)
bpy.context.view_layer.objects.active=obj
bpy.ops.export_scene.fbx(filepath=str(root/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False)
if '--proof' in sys.argv:
    m=bpy.data.materials.new('M_DH_FallenTower');m.use_nodes=True;obj.data.materials.append(m)
    nt=m.node_tree;link=nt.links.new
    bs=nt.nodes.get('Principled BSDF')
    def node(typ):return nt.nodes.new('ShaderNode'+typ)
    def tex(src,linear=True):
        t=node('TexImage');t.image=bpy.data.images.load(str(src));t.interpolation='Closest'
        if linear:t.image.colorspace_settings.name='Non-Color'
        t.image.pack()
        return t.outputs[0]
    link(tex(atlas/'T_DH_MagiciaTower.png',False),bs.inputs['Base Color'])
    mask=node('SeparateColor');link(tex(root/'T_DH_FallenTower_ORM.png'),mask.inputs[0])
    link(mask.outputs[1],bs.inputs['Roughness']);link(mask.outputs[2],bs.inputs['Metallic'])
    flip=node('VectorMath');flip.operation='MULTIPLY_ADD';flip.inputs[1].default_value=(1,-1,1);flip.inputs[2].default_value=(0,1,0)
    link(tex(root.parents[2]/'SurfaceNormals/T_DH_MagiciaTower_N.png'),flip.inputs[0])
    n=node('NormalMap');link(flip.outputs[0],n.inputs['Color']);link(n.outputs[0],bs.inputs['Normal'])
    sand=bpy.data.meshes.new('Dune reference')
    sand.from_pydata([(i,j,ground(i,j)) for i in range(-48,49)for j in range(-48,49)],[],
     [(i,i+97,i+98,i+1)for i in range(97*96) if i%97<96]);sand.update()
    o=bpy.data.objects.new('Dune reference - preview only',sand);sc.collection.objects.link(o)
    f=bpy.data.materials.new('Dust');f.use_nodes=True;o.data.materials.append(f)
    f.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.48,.24,.095,1)
    sc.world=bpy.data.worlds.new('Sky');sc.world.color=(.47,.43,.455)
    bpy.ops.object.light_add(type='SUN')
    sun=bpy.context.object;sun.data.energy=3.15;sun.data.angle=.11
    sun.rotation_euler=V((-.57,.81,-1.15)).to_track_quat('-Z','Y').to_euler()
    cam=bpy.data.cameras.new('Overlook');c=bpy.data.objects.new('Overlook',cam);sc.collection.objects.link(c);sc.camera=c
    cam.type='ORTHO';cam.ortho_scale=49.5;c.location=(-67,-21,52)
    c.rotation_euler=(V((0,0,.61))-c.location).to_track_quat('-Z','Y').to_euler()
    sc.render.engine='CYCLES';sc.cycles.samples=4;sc.cycles.max_bounces=1;sc.cycles.use_denoising=True
    sc.render.resolution_x=1420;sc.render.resolution_y=805;sc.render.resolution_percentage=100
    sc.view_settings.view_transform='Standard'
    for o in coll:o.hide_set(True)
    bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
    sc.render.filepath='//FallenTower.png';bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'FallenTower.blend'))
    bpy.ops.render.render(write_still=True)


