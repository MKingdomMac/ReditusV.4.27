"""The north bend sign. Run Blender in background with --python Billboard.py.
Metres, ground pivot, front faces Blender -Y. Back and frame reuse the tower trim sheet.
"""
import bpy,math,json
from mathutils import Vector
from pathlib import Path
assert bpy.app.background
bpy.ops.wm.read_factory_settings(use_empty=True)
root=Path(__file__).resolve().parent
trim=root.parent/'MagiciaTower'
uv=json.loads((trim/'Islands.json').read_text())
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

# Front is intentionally one uninterrupted UV island.
width=24.
bot=11.55
top=bot+9.5625
F.append((0,1,2,3))
V.extend([(-12,0,bot),(12,0,bot),(12,0,top),(-12,0,top)])
T.extend([(0,0),(1,0),(1,1),(0,1)])
# Cold-riveted panels, rear girts, stepped end mouldings.
for k in range(8):
    x=-10.5+3*k
    box(x,.165,2.997,.307,bot,top,'dark',back='reed3')
    box(x-1.48,.4,.18,.2,bot,top,'steel')
for z in (bot+.44,bot+4.8,top-.38):
    box(0,.53,24.1,.34,z-.15,z+.15,'steel')
for s in [-1,1]:
    box(12.15*s,.13,.35,.75,bot-.27,top+.27,'steel')
    for z in (bot-.06,top+.06):
        box(12.14*s,.15,.55,.94,z-.38,z+.38,'pipe')
        box(12.14*s,-.27,.37,.18,z-.19,z+.19,'trim')
    for i in range(3):
        box((12.54-i*.08)*s,.1,.55-i*.13,.41,top-.97-.34*i,top-.7-.34*i,'trim')
for z in (bot-.14,top+.14):
    box(0,.15,24.38,.8,z-.16,z+.16,'steel')
for k in range(-3,4):
    for z in [bot-.15,top+.12]:
        box(3*k,-.24,.3,.14,z-.25,z+.25,'pipe')
# The two tapered truss supports are independent of the drivable bridge.
for x in (-6.65,6.65):
    box(x,.91,1.98,2.44,0,5.32,'dark')
    box(x,.91,2.19,2.68,5.04,5.42,'steel')
    box(x,.91,1.26,1.14,5.42,top+.09,'reed3')
    for s in [-1,1]:box(x+.58*s,.92,.22,1.53,5.38,top+.18,'steel')
    for z in [5.74,10.51,20.62]:box(x,.9,1.64,1.74,z-.19,z+.19,'pipe')
    for d in [-1,1]:
        beam((x,.88,7.03),(x+4.34*d,.88,bot-.19),.52,'steel')
    beam((x,1.4,18.2),(x,3.29,5.1),.38,'dark')
    box(x,3.29,1.1,1.1,0,5.64,'dark')
    beam((x,1.46,9.3),(x,3.15,5.33),.28,'steel')
for k in (-2,-1,0,1,2,3):
    a=(k-1)*3.82
    beam((a,.79,bot+.54),(a+3.82,.79,top-.49),.27,'steel',4,None)
    beam((a,.85,bot-.4),(a+1.91,.85,bot-1.42),.22,'dark',4,None)
    beam((a+1.91,.85,bot-1.42),(a+3.82,.85,bot-.4),.22,'dark',4,None)
box(0,.83,21.53,.39,bot-1.56,bot-1.28,'steel')
# Service ladder, with lost lower rungs and the original dead floodlights.
for x in [-11.84,-11.05]:
    box(x,1.08,.12,.12,8.2,top+.93,'steel')
for i in range(23):
    if i in [1,3,4]:continue
    box(-11.44,1.09,.76,.11,8.61+.59*i,8.72+.59*i,'pipe')
for x in (-8.97,-3,3.04,9):
    lost=(x==3.04)
    beam((x,.27,top+.19),(x,.27,top+1.01),.13,'dark')
    beam((x,.27,top+1.01),(x+.39 if lost else x,-.94,top+.56 if lost else top+1.01),.13,'steel')
    if lost:
        bend([(x+.37,-.93,top+.62),(x+.41,-.95,top+.12),(x+.62,-1.02,top+.04)],.055)
    else:
        box(x,-1,.99,.66,top+.63,top+.97,'dark')
        box(x,-1,.83,.5,top+.56,top+.67,'dust')
for a,b,d in [(-11.8,-6.6,3.03),(-6.6,6.6,3.29),(-6.6,6.6,2.55),(6.6,11.92,2.24)]:
    bend([(a+(b-a)*i/8,.28,bot-.14-d*math.sin(i*math.pi/8)) for i in range(9)],.095)
bend([(9.3,.3,bot-1.31),(9,.14,bot-2.85),(9.54,.02,bot-4.01),(9.2,.08,bot-4.75)],.08)
# A slight lean in the panel and its cross members, above the vertical footings.
V=[(x,y,z-.022*x*min(z/10,1)) for x,y,z in V]
name='SM_DH_FabriciusBillboard'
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
def material(n,folder,relative,snap=False):
    mat=bpy.data.materials.new('M_DH_'+n)
    mat.use_nodes=True
    nt=mat.node_tree
    tex=nt.nodes.new('ShaderNodeTexImage')
    tex.location=(-440,310)
    tex.image=bpy.data.images.load(str(folder/('T_DH_'+n+'.png')))
    tex.interpolation='Closest'
    nt.links.new(tex.outputs['Color'],nt.nodes['Principled BSDF'].inputs['Base Color'])
    if snap:
        uv_node=nt.nodes.new('ShaderNodeTexCoord')
        uv_node.location=(-1460,310)
        signal=uv_node.outputs['UV']
        for i,(mode,param) in enumerate([('MULTIPLY',(256,102,1)),('FLOOR',None),('ADD',(.5,.5,0)),('DIVIDE',(256,102,1))]):
            op=nt.nodes.new('ShaderNodeVectorMath')
            op.operation=mode
            op.location=(-1260+i*200,310)
            if param:op.inputs[1].default_value=param
            nt.links.new(signal,op.inputs[0])
            signal=op.outputs[0]
        nt.links.new(signal,tex.inputs['Vector'])
    nt.nodes['Principled BSDF'].inputs['Roughness'].default_value=.94
    ob.data.materials.append(mat)
    tex.image.pack()
    tex.image.filepath=relative+'T_DH_'+n+'.png'
material('FabriciusBillboard',root,'//',True)
material('MagiciaTower',trim,'//../MagiciaTower/')
for p in mesh.polygons:p.material_index=0 if p.index==0 else 1
bpy.ops.export_scene.fbx(filepath=str(root/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_tspace=True,use_triangles=True,add_leaf_bones=False)
print('BILLBOARD export',len(mesh.polygons),'faces',sum(len(p.vertices)-2 for p in mesh.polygons),'triangles')
scene.world=bpy.data.worlds.new('Dust')
scene.world.use_nodes=True
sky=scene.world.node_tree.nodes['Background']
sky.inputs[0].default_value=(.75,.68,.68,1)
sky.inputs[1].default_value=.63
def sun(angle,color,intensity):
    lamp=bpy.data.lights.new('West light','SUN')
    lamp.energy=intensity
    lamp.color=color
    lamp.angle=.08
    obj=bpy.data.objects.new('West light',lamp)
    scene.collection.objects.link(obj)
    obj.rotation_euler=Vector(angle).to_track_quat('-Z','Y').to_euler()
sun((.65,1,-.52),(1,.91,.77),2.55)
sun((-.15,-1,-.38),(1,.61,.24),2.1)
cam=bpy.data.cameras.new('Elevation')
c=bpy.data.objects.new('Elevation',cam)
scene.collection.objects.link(c)
scene.camera=c
cam.type='ORTHO'
cam.ortho_scale=29.8
c.location=(18,-84,20)
c.rotation_euler=(Vector((0,0,11.1))-c.location).to_track_quat('-Z','Y').to_euler()
scene.render.engine='CYCLES'
scene.cycles.samples=6
scene.cycles.max_bounces=2
scene.cycles.use_denoising=True
scene.render.resolution_x=1200
scene.render.resolution_y=960
scene.render.resolution_percentage=100
scene.view_settings.view_transform='Standard'
scene.render.filepath='//FabriciusBillboard.png'
scene.render.film_transparent=True
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        view=area.spaces.active
        view.shading.color_type='TEXTURE'
        view.overlay.show_overlays=False
        view.region_3d.view_perspective='CAMERA'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'FabriciusBillboard.blend'))
bpy.ops.render.render(write_still=True)

