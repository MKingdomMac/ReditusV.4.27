"""Camp households and trades. UV rectangles in CampLife.aseprite, in top-down pixel units."""
import bpy, json
from pathlib import Path

out = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
bpy.context.preferences.filepaths.save_version = 0
image = bpy.data.images.load(str(out/'T_RC2_CampLife.png'))
assert tuple(image.size) == (1024,1024)
image.pack()
mat = bpy.data.materials.new('M_RC2_CampLife')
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
timber=(98,152,162,12)

def face(coords,rect,rotate=False):
    n=len(points)
    points.extend(tuple(.01*v for v in xyz) for xyz in coords)
    faces.append(tuple(range(n,n+4)))
    x,y,a,b=rect
    uv=[(x,y+b),(x+a,y+b),(x+a,y),(x,y)]
    if rotate:uv=uv[1:]+uv[:1]
    maps.extend(((u/1024,1-v/1024) for u,v in uv))

def panel(x,y,z,width,height,rect,rotate=False):
    face(((x,y,z),(x+width,y,z),(x+width,y,z+height),(x,y,z+height)),rect,rotate)

def cap(x,y,z,width,depth,rise,rect):
    face(((x,y,z),(x+width,y,z),(x+width,y+depth,z+rise),(x,y+depth,z+rise)),rect)

def side(x,y,z,depth,height,rise,rect):
    face(((x,y,z),(x,y+depth,z),(x,y+depth,z+height+rise),(x,y,z+height)),rect)


def start():
    global points,faces,maps,hulls
    points,faces,maps,hulls=[],[],[],[]
def hull(x,y,z,w,d,h):hulls.append(((x,y,z),(w,d,h)))
def emit(name):
    n='SM_RC2_'+name
    m=bpy.data.meshes.new(n)
    m.from_pydata(points,[],faces)
    m.update()
    assert not m.validate()
    uv=m.uv_layers.new(name='LifeAtlas')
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

    start()
start()
roof=(4,652,208,138)
desk=(220,652,106,49)
drape=(336,652,99,63)
def bench(x,y,z,w,d,h,top):
    cap(x,y,z+h,w,d,0,top)
    panel(x,y,z+h-8,w,8,timber)
    for dx in (0,w-7):
        side(x+dx,y,z+h-8,d,8,0,timber)
        for dy in (4,d-4):panel(x+dx,y+dy,z,7,h-6,timber,True)

# Recess the adit between two angled scree faces.
wall=(4,4,382,142)
for i,(x1,x2,y1,y2) in enumerate([(-535,-311,-157,-42),(-311,-166,-42,0),(-166,166,0,0),(166,355,0,-85),(355,537,-85,-120)]):
    left=[4,80,132,251,316,386]
    face(((x1,y1,-4),(x2,y2,-4),(x2,y2,390),(x1,y1,390)),(left[i],4,left[i+1]-left[i],142))
    hull((x1+x2)*.5,(y1+y2)*.5+4,109,x2-x1,abs(y1-y2)+28,230)
cap(-95,-478,1.4,190,479,0,(392,4,110,142))
for x in (-142,126):
    side(x,-80,0,80,209,16,(867,5,70,83))
    panel(x-8,-80,0,16,210,timber,True)
cap(-150,-84,210,300,86,16,roof)
panel(-150,-84,199,300,12,timber)
emit('Quarry')
panel(-277,0,0,554,291,(508,4,214,112))
hull(0,13,110,416,42,230)
for x in (-148,148):
    panel(x-7,-166,0,14,157,timber,True)
    side(x,-166,138,167,13,49,timber)
    hull(x,-166,72,14,14,157)
cap(-162,-170,156,324,182,53,roof)
panel(-164,-171,144,328,13,timber)
panel(-129,-82,135,85,228,(728,4,51,137))
side(-69,-82,187,49,164,0,(737,8,31,91))
emit('Smithy')
cap(-415,-310,0.75,830,620,0,(746,536,240,208))
rail=(98,170,154,45)
for x in (-420,420):
    for j in (-310,0):side(x,j,-2,310,92,0,rail)
    hull(x,0,44,11,620,96)
for x in (-420,-140,140):panel(x,310,-2,280,92,rail)
hull(0,310,44,840,12,96)
for x in (-420,125):
    panel(x,-310,-2,295,92,rail)
    hull(x+147,-310,44,295,12,96)
emit('Byre')
panel(-76,0,-4,152,215,(785,4,74,105))
for x in (-65,65):side(x,0,0,148,161,-5,(866,4,71,85))
for x in (-74,0):face(((x,-5,158 if x else 207),(x+74,-5,207 if x else 158),(x+74,154,202 if x else 153),(x,154,153 if x else 202)),roof)
hull(0,74,82,130,148,175)
emit('Privy')
bench(-55,-32,0,110,64,47,(4,152,88,49))
for x in (-89,67):bench(x,-35,0,22,70,23,timber)
hull(0,0,24,114,66,50)
emit('Chess')
bench(-75,0,0,150,64,52,desk)
hull(0,32,27,150,64,54)
emit('Ledger')
def room(name,i,w,d,stone=False):
    # Rooms are entered at Y=0. Leave the central aisle clear.
    rug=(4+i*250,334,240,190)
    skin=(4+i*250,238,244,90)
    back=(4+245*(i%3),536,236,106) if stone else skin
    cap(-w,0,1.15,2*w,d,0,rug)
    panel(-w,d,0,2*w,202 if not stone else 238,back)
    for sign in (-1,1):
        face(((sign*w,0,0),(sign*w,d,0),(sign*w,d,165),(sign*w,0,63)),skin)
        hull(sign*w,d/2,70,14,d,148)
        hull(sign*(w+57)/2,1,75,w-57,16,158)
        panel(sign*w-5,d-6,0,10,178,timber,True)
    hull(0,d,85,w*2,16,180)
    left=i%2==0
    bed=-w+21 if left else w-93
    bench(bed,d-160,1,72,127,15,(446,652,72,119))
    x=w-144 if left else -w+28
    bench(x,d-74,1,116,55,48,desk if i!=2 else timber)
    if i!=1:panel(bed-12,d-33,86,96,64,drape)
    if i in (1,3):bench(x+49,d-106,1,32,27,25,timber)
    if stone:hull(bed+36,d-97,24,70,123,50)
    if not stone:cap(-32,54,2.1,64,64,0,(526,652,65,64))
    emit(name)
for i,tag in enumerate(('Saffron','Pine','Ochre','Indigo')):
    room('Round'+tag,i,222,435)
    room('Lean'+tag,i,170,316)
for i,tag in enumerate(('Widow','Drones','Cistern')):
    room('Stone'+tag,i,272 if i<2 else 234,336 if i<2 else 257,True)
(out/'LifeGeometry.json').write_text(json.dumps(meta))
print(meta)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'CampLife.blend'))

