"""Water court. UV rectangles in WaterHouse.aseprite, in top-down pixel units."""
import bpy, json
from pathlib import Path

out = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
bpy.context.preferences.filepaths.save_version = 0
image = bpy.data.images.load(str(out/'T_RC2_WaterHouse.png'))
assert tuple(image.size) == (512,512)
image.pack()
mat = bpy.data.materials.new('M_RC2_WaterHouse')
mat.use_nodes = True
nodes, links = mat.node_tree.nodes, mat.node_tree.links
bsdf = nodes.get('Principled BSDF')
tex = nodes.new('ShaderNodeTexImage')
tex.image = image
tex.interpolation = 'Closest'
tex.location = (-400,290)
links.new(tex.outputs['Color'],bsdf.inputs['Base Color'])
links.new(tex.outputs['Alpha'],bsdf.inputs['Alpha'])
bsdf.inputs['Roughness'].default_value=1
mat.surface_render_method='DITHERED'
meta={}
timber=(212,222,184,12)

def face(coords,rect,rotate=False):
    n=len(points)
    points.extend(tuple(.01*v for v in xyz) for xyz in coords)
    faces.append(tuple(range(n,n+4)))
    x,y,a,b=rect
    uv=[(x,y+b),(x+a,y+b),(x+a,y),(x,y)]
    if rotate:uv=uv[1:]+uv[:1]
    maps.extend(((u/512,1-v/512) for u,v in uv))

def panel(x,y,z,width,height,rect,rotate=False):
    face(((x,y,z),(x+width,y,z),(x+width,y,z+height),(x,y,z+height)),rect,rotate)

def cap(x,y,z,width,depth,rise,rect):
    face(((x,y,z),(x+width,y,z),(x+width,y+depth,z+rise),(x,y+depth,z+rise)),rect)

def side(x,y,z,depth,height,rise,rect):
    face(((x,y,z),(x,y+depth,z),(x,y+depth,z+height+rise),(x,y,z+height)),rect)


def pipe(start,end,r):
    # Low-poly elbows get their clamps and patina entirely from the texture.
    from mathutils import Vector
    from math import sin,cos,pi
    a,b=Vector(start),Vector(end)
    d=(b-a).normalized()
    u=Vector((0,0,1)) if abs(d.z)<.5 else Vector((1,0,0))
    v=d.cross(u)
    def loop(i):
        t=pi*(i+.5)/3
        return (cos(t)*u+sin(t)*v)*r
    for i in range(6):
        k,q=loop(i),loop(i+1)
        face((a+k,b+k,b+q,a+q),(176,254+i*4,128,4))
    for p in (a,b):
        for i in (0,3):face(tuple(p+loop(i+j) for j in range(4)),(181,258,9,9))

def build(line):
    global points,faces,maps
    points,faces,maps=[],[],[]
    name='CisternLine' if line else 'WaterHouse'
    hulls=[]
    if line:
        # Pivot shared with the house. The supplied main terminates at (1606,1600).
        pipe((134,-360,14),(385,-360,14),13)
        pipe((375,-370,14),(375,-12,14),13)
        pipe((375,-20,5),(375,-20,215),13)
        pipe((207,-14,135),(379,-20,135),10)
        # Only the boardwalk blocks pawns. Low pipes remain passable.
        for y,depth,z,rise,v,height in ((-466,81,1,31,310,40),(-385,50,32,0,294,16),(-335,81,32,-31,254,40)):
            cap(-8,y,z,126,depth,rise,(318,v,64,height))
            for x in (-8,118):
                face(((x,y,z-11),(x,y+depth,z+rise-11),(x,y+depth,z+rise),(x,y,z)),timber)
            hulls.append(((55,y+depth*.5,z+rise*.5-6),(125,depth,12),rise))
    else:
        # An inhabited pump station. A small core beneath a canopy using the old masonry.
        panel(-252,-4,0,504,267,(4,4,210,108))
        panel(-249,271,0,498,267,(358,4,150,108))
        side(-249,-3,0,274,260,20,(222,4,130,108))
        side(249,-3,0,274,258,20,(222,4,130,108))
        face(((-227,-46,153),(225,-49,167),(235,275,210),(-209,273,190)),(4,116,202,132))
        panel(-51,-12,2,102,134,(332,116,44,60))
        cap(-54,-55,2,108,54,0,(4,254,50,24))
        # Draw-off hatch to the right of the door.
        cap(58,-112,142,191,112,25,(212,116,112,64))
        panel(56,-99,117,196,32,(212,188,224,28))
        panel(236,-96,0,11,154,timber,True)
        panel(60,-96,0,11,154,timber,True)
        panel(115,-55,144,78,86,(384,116,38,42))
        panel(-163,202,173,100,125,(432,116,66,66))
        panel(-259,-19,0,136,51,(60,254,106,40))
        panel(200,-21,0,74,34,(60,254,106,40))
        hulls=[((0,134,95),(494,274,194)),((155,-49,29),(185,99,64))]
    n='SM_RC2_'+name
    m=bpy.data.meshes.new(n)
    m.from_pydata(points,[],faces)
    m.update()
    assert not m.validate()
    uv=m.uv_layers.new(name='WaterAtlas')
    for i,p in enumerate(maps):uv.data[i].uv=p
    m.materials.append(mat)
    obj=bpy.data.objects.new(n,m)
    scene.collection.objects.link(obj)
    group=[obj]
    for i,shape in enumerate(hulls):
        p,d=shape[:2]
        bpy.ops.mesh.primitive_cube_add(size=1,location=tuple(k*.01 for k in p))
        b=bpy.context.object
        b.name='UCX_'+n+'_%02d'%i
        b.dimensions=tuple(k*.01 for k in d)
        bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
        if len(shape)==3:
            # Shear the box to the exact slope so adjacent hulls share an edge.
            for vert in b.data.vertices:
                vert.co.z+=vert.co.y*shape[2]/d[1]
        b.hide_render=True
        group.append(b)
    bpy.ops.object.select_all(action='DESELECT')
    for ob in group:ob.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(out/(n+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False,colors_type='NONE')
    for ob in group[1:]:ob.hide_set(True)
    meta[name]=[len(faces),len(hulls)]

build(False)
build(True)
(out/'WaterGeometry.json').write_text(json.dumps(meta))
print(meta)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'WaterHouse.blend'))

