"""Build the tower in metres. +Z up, front towards Blender -Y, Unreal +Y.
Run Atlas.js with node first, then blender -b --factory-startup -P Tower.py.
"""
import bpy, math, random, json, sys
from mathutils import Vector
from pathlib import Path
assert bpy.app.background
bpy.ops.wm.read_factory_settings(use_empty=True)
root=Path(__file__).resolve().parent
uv=json.loads((root/'Islands.json').read_text())
R=random.Random(472)
V=[];F=[];T=[]
def face(pts,skin,rect=(0,0,1,1)):
    x,y,w,h=uv[skin]
    a,b,c,d=rect
    coords=[(a,d),(c,d),(c,b),(a,b)]
    if len(pts)==3:coords=[(a,d),(c,d),((a+c)/2,b)]
    F.append(tuple(range(len(V),len(V)+len(pts))))
    V.extend(tuple(p) for p in pts)
    T.extend([((x+.5+(w-1)*u)/512,1-(y+.5+(h-1)*v)/512)for u,v in coords])
def block(l,r,f,b,z,t,skin='terra',front=None,side=None,top=None,back=None):
    assert r>l and b>f and t>z
    pts=[(l,f),(r,f),(r,b),(l,b)]
    for i,s in enumerate([front,side,back,side]):
        a,c=pts[i],pts[(i+1)%4]
        face([(*a,z),(*c,z),(*c,t),(*a,t)],s or skin)
    face([(*p,t) for p in pts],top or 'dust')
    face([(*p,z) for p in reversed(pts)],'dark')
def box(x,y,sx,sy,z,t,*args,**kw):
    block(x-sx/2,x+sx/2,y-sy/2,y+sy/2,z,t,*args,**kw)
def beam(a,b,width,skin='steel',n=4,cap='dark'):
    a,b=Vector(a),Vector(b)
    ax=(b-a).normalized()
    i=ax.orthogonal().normalized()
    j=ax.cross(i)
    p=[(math.cos(k*math.tau/n)*i+math.sin(k*math.tau/n)*j)*width*.5 for k in range(n)]
    for k,e in enumerate(p):
        q=p[(k+1)%n]
        face([a+q,b+q,b+e,a+e],skin)
    if cap:
        for k in range(n):
            if k==0 or k==n-1:continue
            face([b+p[0],b+p[k],b+p[k+1]],cap)
            face([a+p[0],a+p[k+1],a+p[k]],cap)
def bend(points,width,skin='cable',n=4):
    for a,b in zip(points,points[1:]):
        beam(a,b,width,skin,n,None)
def bay(cracked=False):
    return 'bay'+str(R.randrange(4)+(4 if cracked or R.random()<.17 else 0))
def wall(x,y,a,b,z,t,count,cracked=False):
    for i in range(count):
        u,v=i/count,(i+1)/count
        p=(x+(a-x)*u,y+(b-y)*u);q=(x+(a-x)*v,y+(b-y)*v)
        face([(*p,z),(*q,z),(*q,t),(*p,t)],bay(cracked))
def floor(l,r,f,b,z,t,n,k):
    wall(l,f,r,f,z,t,n)
    wall(r,f,r,b,z,t,k)
    wall(r,b,l,b,z,t,n)
    wall(l,b,l,f,z,t,k)
    face([(l,f,t),(r,f,t),(r,b,t),(l,b,t)],'dark')
    face([(l,b,z),(r,b,z),(r,f,z),(l,f,z)],'dark')
def pilaster(x,y,w,d,z,t,mat,cap=True):
    for i in range(math.ceil((t-z)/12)):
        z0=z+i*12
        box(x,y,w,d,z0,min(z0+12,t),'terra',mat,mat,'dust',mat)
    if cap:
        box(x,y,w+.12,d+.12,t-.15,t+.09,'trim')
# Buried podium and a two-level entrance under its own sunrise.
for i in range(6):
    floor(-12.6,12.6,-9.6,9.6,3.2*i,3.2*(i+1),6,5)
for height in [3.25,6.4,18.97]:
    block(-12.81,12.81,-9.77,9.77,height-.34,height,'trim')
for s in [-1,1]:
    for x in [-12.36,-8.4,-4.2,0,4.2,8.4,12.36]:
        pilaster(x,s*9.65,1.04 if abs(x)>12 else .82,.68,0,19.67,'reed0' if x else 'reed2')
        pilaster(x,s*9.91,1.37,.86,0,6.72,'reed1')
    for y in [-5.76,-1.92,1.92,5.76]:
        pilaster(s*12.65,y,.57,.68,0,19.5,'reed1')
    if s==1: block(-3.35,3.35, -10.66,-10.19,0,5.5,'terra','door')
    pilaster(3.54*s,-10.57,.94,1.33,0,7,'reed2')
    pilaster(2.54*s,-10.42,.86,1.1,5.48,8,'reed0')
block(-2.18,2.18,-10.92,-9.72,5.4,8.97,'sandstone','fan')
block(-3.28,3.28,-11.1,-9.9,5.07,5.52,'trim')

# The breach cuts through the entire south-east corner. Separate floor
# plates keep the sky visible, with a few twisted beams still spanning it.
for i,(r,b) in enumerate([(8.4,-2.4),(5.7,1.8),(4.2,3.7),(6.1,2.8)]):
    z=19.2+i*3.2
    l,f=-10.5,-8.8
    wall(l,f,r,f,z,z+3.2,round((r-l)/4.2))
    wall(10.5,b,10.5,8.8,z,z+3.2,round((8.8-b)/4.4))
    wall(2.1 if i>0 else 10.5,8.8,l,8.8,z,z+3.2,3 if i>0 else 5)
    wall(l,8.8,l,f,z,z+3.2,4)
    # recessed core behind the missing rooms
    block(-5,.16,-5.6,6,z,z+3.2,'dark')
    if i>0:
        for k in range(3):
            x=R.uniform(2.6,9.42)
            box(x,8.42,.62,.59,z+.3,z+R.uniform(.53,1.33),'dark')
    for k in range(4):
        x=r+R.uniform(.16,1.06)
        box(x,f+.3,.63,.59,z+.15,z+R.uniform(.46,.91),'dust')
    block(r-.32,r,f+.04,-6.1,z,z+3.2,'dust')
    block(8.4,10.5,b,b+.32,z,z+3.2,'terra')
    block(l,r,f,8.8,z-.04,z+.3,'terra')
    block(r,10.5,b,8.8,z-.04,z+.3,'terra')
    for j in range(4):
        d=R.uniform(.38,1.3)
        box(r+R.uniform(-.1,.26)+.27*j,f+.31,.61,.68,z+3.2-d/(.6+j*.52),z+3.2,'dust')
        box(r+R.uniform(.5,1.1),f+1+j*1.5,2.5,1.32,z-.04,z+R.uniform(.18,.43),'sandstone')
    if i==2:
        block(r,10.12,-8.4,b,z-.04,z+.21,'terra')
        block(4.4,9.8,-8.69,-8.4,z-.14,z+.29,'trim')
        pilaster(9.37,-7.8,.43,.43,z-3.2,z,'reed3',False)
    if i>0:
        beam((r-.22,f+.27,z+3.03),(r+2.8,f+R.uniform(-.8,1.52),z+2.38),.3)
        beam((10.26,b,z+3.08),(10.1,b-2.9,z+2.31),.23)
    for j in range(3):
        x=r+R.random()*.9
        beam((x,f+1,z+3.2),(x-.27,f+1,z+R.uniform(1.75,2.8)),.09,'cable',3,None)
for x in [-10.25,-6.3,0,4.17]:
    pilaster(x,-8.98,1.14 if x else 1.85,.77,19.2,32.64,'reed0' if x else 'reed2')
    pilaster(x if x else -.47,-9.4,.24,.24,19.2,32.53,'reed1',False)
for x in [-10.25,-6.3,-2.1,2.1,6.3,10.25]:
    pilaster(x,8.79,.9,.65,19.2,32.5,'reed0')
for y in [-4.4,0,4.4]:
    pilaster(-10.58,y,.6,.85,19.2,32.4,'reed0')
pilaster(10.56,4.56,.58,.82,19.2,32.35,'reed1')
block(-10.82,10.84,-9.12,9.08,31.84,32.29,'trim')
floor(-10.48,10.48,-8.85,8.85,32.29,35.3,5,4)
for j in range(9):
    x=4.92+.63*j
    box(x,-8.82,.67,.9,31.8-R.uniform(.12,1.05),32.09,'terra')
    if j%3==0:beam((x,-8.68,31.9),(x+.13,-8.73,30.26),.114,'steel',4,None)
for x in [-10.23,-6.3,0,6.3,10.23]:
    pilaster(x,-9.01,1.24,.8,32.04,35.72,'reed0')
for s in [-1,1]:
    for y in [-4.2,0,4.2]:
        pilaster(s*10.56,y,.66,.57,32.24,35.26,'reed1')
# Setbacks, fluted fins and a sunburst carved into both faces of the crown.
block(-10.61,10.61,-9.04,9.04,35.02,35.37,'trim')
floor(-7.6,7.6,-7.18,7.18,35.37,38.57,4,3)
for s in [-1,1]:
    for x in [-7.29,-3.78,0,3.78,7.29]:
        pilaster(x,s*7.28,1.01,.83,35.1,38.94,'reed0')
    pilaster(0,s*8.06,2.27,2.53,31.95,38.9,'reed2')
    for j,t in enumerate([44.9,44.14,43.05,41.7,40.4]):
        x=(.57+1.14*j)*s
        box(x,0,1.14,12.1-j*.11,38.52,t,'terra','reed1','terra',back='reed1')
        for side in [-1,1]:
            pilaster(x,side*6.17,1.06,.89,38.46,t+.26,'reed0')
    pilaster(s*6.41,0,1.4,8.5,38.4,39.95,'reed1')
block(-5.47,5.47,-6.7,6.7,38.74,40.57,'terra')
for s in [-1,1]:
    # Recessed fan, with the extremities following the stepped silhouette.
    for i in range(9):
        x,y= -5.4+1.2*i,-4.2+1.2*i
        h=44.96-max(0,abs(i-4)-.25)*1.13
        a,b=(x,y) if s==-1 else (-x,-y)
        face([(a,6.72*s,38.57),(b,6.72*s,38.57),(b,6.72*s,h),(a,6.72*s,h)],'fan',(i/9,(44.96-h)/6.39,(i+1)/9,1))
    pilaster(0,6.88*s,1.62,.73,38.53,45.44,'reed2')
    pilaster(0,7.29*s,.54,.42,38.53,45.67,'reed0',False)
# Dead sign and the loop of slack cable below it.
block(-12.04,12.04,-10.9,-10,13.51,20.02,'steel','sign',top='steel')
for x in [-11.54,-9.24,-4.85,-.51,3.94,8.98,11.51]:
    box(x,-10.89,.64,.31,19.44,20.19,'steel')
    box(x,-10.89,.56,.29,13.33,14.04,'steel')
    for z in [13.7,19.8]:
        beam((x,-10.94,z),(x,-11.15,z),.25,'trim',6)
for a,b,d in [(-11.52,-9.24,1.56),(-9.24,-4.85,1.18),(3.94,8.98,1.8),(3.94,8.98,1.31)]:
    bend([(a+(b-a)*j/6,-10.86+.13*math.sin(j),13.52-d*math.sin(math.pi*j/6))for j in range(7)],.094)
for x in [-11.27,-.49,9.3,11.42]:
    bend([(x,-10.8,13.51),(x+.18,-10.93,12.74),(x+.07,-10.87,R.uniform(11.8,12.54))],.086)
# The old pressure main. Chunky, banded and severed below the sign.
pipe=[(12.29,-8.8,18.54),(13.26,-8.8,18.54),(13.62,-8.8,18.23),(13.62,-8.8,10.57),(13.62,-8.38,10.07),(13.62,-4.14,10.07),(13.62,-3.74,9.56),(13.62,-3.74,1.86)]
bend(pipe,.93,'pipe',8)
for z in [3,6.64,9.28,11.45,14.73,17.64]:
    y=-8.8 if z>10 else -3.74
    beam((13.62,y,z),(13.62,y,z+.21),1.14,'trim',8)
beam((11.02,-7.32,19.12),(14.35,-7.32,20.76),1.06,'pipe',8)
beam((14.19,-7.32,20.68),(14.4,-7.32,20.8),1.33,'trim',8,'cable')

name='SM_DH_MagiciaTower'
mesh=bpy.data.meshes.new(name)
mesh.from_pydata(V,[],F)
mesh.update()
layer=mesh.uv_layers.new(name='Atlas')
for loop in mesh.loops: layer.data[loop.index].uv=T[loop.vertex_index]
assert not mesh.validate(verbose=True)
ob=bpy.data.objects.new(name,mesh)
scene=bpy.context.scene
scene.collection.objects.link(ob)
ob.select_set(True)
bpy.context.view_layer.objects.active=ob
mat=bpy.data.materials.new('M_DH_MagiciaTower')
mat.use_nodes=True
nt=mat.node_tree
tex=nt.nodes.new('ShaderNodeTexImage')
tex.location=(-430,320)
tex.image=bpy.data.images.load(str(root/'T_DH_MagiciaTower.png'))
tex.interpolation='Closest'
nt.links.new(tex.outputs['Color'],nt.nodes['Principled BSDF'].inputs['Base Color'])
nt.nodes['Principled BSDF'].inputs['Roughness'].default_value=.94
ob.data.materials.append(mat)
bpy.ops.export_scene.fbx(filepath=str(root/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_tspace=True,use_triangles=True,add_leaf_bones=False)
tex.image.pack()
tex.image.filepath='//T_DH_MagiciaTower.png'
print('TOWER export',len(mesh.polygons),'faces',sum(len(p.vertices)-2 for p in mesh.polygons),'triangles')
scene.world=bpy.data.worlds.new('Dust')
scene.world.use_nodes=True
sky=scene.world.node_tree.nodes['Background']
sky.inputs[0].default_value=(.75,.68,.68,1)
sky.inputs[1].default_value=1.14
def sun(angle,color,intensity):
    lamp=bpy.data.lights.new('West light','SUN')
    lamp.energy=intensity
    lamp.color=color
    lamp.angle=.08
    obj=bpy.data.objects.new('West light',lamp)
    scene.collection.objects.link(obj)
    obj.rotation_euler=Vector(angle).to_track_quat('-Z','Y').to_euler()
sun((.65,1,-.52),(1,.81,.53),3.8)
sun((-.15,-1,-.38),(1,.61,.24),2.1)
cam=bpy.data.cameras.new('Elevation')
c=bpy.data.objects.new('Elevation',cam)
scene.collection.objects.link(c)
scene.camera=c
cam.type='ORTHO'
cam.ortho_scale=53
c.location=(39,-85,33)
c.rotation_euler=(Vector((0,0,22.5))-c.location).to_track_quat('-Z','Y').to_euler()
scene.render.engine='CYCLES'
scene.cycles.samples=12
scene.cycles.max_bounces=2
scene.cycles.use_denoising=True
scene.render.resolution_x=840
scene.render.resolution_y=1050
scene.render.resolution_percentage=100
scene.view_settings.view_transform='Standard'
scene.render.filepath='//MagiciaTower.png'
scene.render.film_transparent=True
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        view=area.spaces.active
        view.shading.color_type='TEXTURE'
        view.overlay.show_overlays=False
        view.region_3d.view_perspective='CAMERA'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'MagiciaTower.blend'))
bpy.ops.render.render(write_still=True)

