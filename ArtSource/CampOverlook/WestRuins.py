"""West lane shells. UV rectangles in WestRuins.aseprite, in top-down pixel units."""
import bpy, json
from pathlib import Path

out = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
bpy.context.preferences.filepaths.save_version = 0
image = bpy.data.images.load(str(out/'T_RC2_WestRuins.png'))
assert tuple(image.size) == (512,512)
image.pack()
mat = bpy.data.materials.new('M_RC2_WestRuins')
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
timber=(232,426,160,11)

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

def build(shop):
    global points,faces,maps
    points,faces,maps=[],[],[]
    name='DroneRuin' if shop else 'WidowRuin'
    hulls=[((0,174,114),(569,365,242))]
    walls=(244 if shop else 4,4,224,108)
    rear=(walls[0],116,224,108)
    scar=(404 if shop else 300,228,100,118)
    low=(300 if shop else 404,228,100,118)
    # Original foundations. The surviving living space occupies only their centre.
    panel(-284,-8,0,568,270,walls)
    panel(-284,326,0,568,305,rear)
    side(-284,-8,0,334,180 if shop else 349,12,scar)
    side(284,-8,0,334,294 if shop else 174,14,scar)
    cap(-282,-8,1,564,337,0,(232,442,84,61))
    # Half-height return walls seen where the eaves have collapsed.
    side(-138 if shop else -116,-6,0,298,199,55,low)
    side(119 if shop else 143,-6,0,298,215,24,low)
    panel(-51,-19,3,102,133,(51 if shop else 4,350,44,58))
    cap(-51,-49,2,106,39,0,(324,442,50,27))
    if shop:
        # Left corner sags over a reclaimed sheet of corrugated metal.
        face(((-226,-74,139),(135,-60,170),(144,281,209),(-200,244,178)),(152,228,142,118))
        face(((-190,-32,123),(205,-38,160),(205,-38,186),(-190,-32,149)),(4,491,180,15))
        panel(223,-52,0,132,216,(400,350,81,128))
        panel(-243,-80,0,144,66,(252,350,60,36))
        panel(-292,-26,0,136,65,(134,426,92,43))
        panel(186,-23,0,113,39,(4,426,124,35))
        cap(78,-110,46,147,60,0,(186,386,62,24))
        panel(78,-110,0,147,82,(186,350,62,32))
        panel(78,-50,0,147,46,(186,364,62,18))
        hulls.extend([((152,-80,23),(149,60,55)),((-171,-77,28),(142,62,59))])
    else:
        face(((-134,-82,164),(202,-67,136),(164,280,178),(-150,260,206)),(4,228,142,118))
        face(((-115,-40,132),(137,-40,110),(137,-40,140),(-115,-40,162)),(4,474,180,15))
        face(((136,-39,0),(147,-39,0),(139,-39,145),(128,-39,145)),timber,True)
        panel(-446,-28,0,199,133,(94,350,92,72))
        panel(-383,-40,0,53,57,(320,350,26,29))
        panel(-189,-67,0,80,74,(354,350,37,36))
        panel(116,-29,0,182,52,(4,426,124,35))
        panel(-288,-32,0,108,34,(4,426,124,35))
        hulls.extend([((-147,-54,24),(81,51,52)),((-357,-10,25),(51,50,52))])
    n='SM_RC2_'+name
    m=bpy.data.meshes.new(n)
    m.from_pydata(points,[],faces)
    m.update()
    assert not m.validate()
    uv=m.uv_layers.new(name='WestAtlas')
    for i,p in enumerate(maps):uv.data[i].uv=p
    m.materials.append(mat)
    obj=bpy.data.objects.new(n,m)
    scene.collection.objects.link(obj)
    group=[obj]
    for i,(p,d) in enumerate(hulls):
        bpy.ops.mesh.primitive_cube_add(size=1,location=tuple(k*.01 for k in p))
        b=bpy.context.object
        b.name='UCX_'+n+'_%02d'%i
        b.dimensions=tuple(k*.01 for k in d)
        bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
        b.hide_render=True
        group.append(b)
    bpy.ops.object.select_all(action='DESELECT')
    for ob in group:ob.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(out/(n+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False,colors_type='NONE')
    for ob in group[1:]:ob.hide_set(True)
    meta[name]=[len(faces),len(hulls)]
    # Preview layout only. The exported pivots remain at the door.
    if shop:
        for ob in group:ob.location.x-=11;ob.location.y+=2.5

build(False)
build(True)
(out/'RuinGeometry.json').write_text(json.dumps(meta))
print(meta)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'WestRuins.blend'))

