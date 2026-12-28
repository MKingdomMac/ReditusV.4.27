"""Camp households and trades. UV rectangles in Town.aseprite, in top-down pixel units."""
import bpy, json
from pathlib import Path

out = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
bpy.context.preferences.filepaths.save_version = 0
image = bpy.data.images.load(str(out/'T_RC2_Town.png'))
assert tuple(image.size) == (1024,1024)
image.pack()
mat = bpy.data.materials.new('M_RC2_Town')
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
panels=json.loads((out/'TradesUV.json').read_text())
exterior=mat.copy()
exterior.name='TradesHomes'
paint=bpy.data.images.load(str(out/'T_RC2_Trades.png'))
assert tuple(paint.size)==(2048,2048)
paint.pack()
exterior.node_tree.nodes[tex.name].image=paint
meta={}
timber=(755,497,162,12)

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
    fitted=name.startswith('House')
    # Face coordinates use 1024 units. The original town sheet is the upper left quarter.
    for i,p in enumerate(maps):uv.data[i].uv=(.5*p[0],.5+.5*p[1]) if fitted else p
    # Keep the FBX slot name stable. Unreal adds a fallback section if it changes.
    other,current=(mat,exterior) if fitted else (exterior,mat)
    other.name='TradesHomes' if not fitted else 'TownInterior'
    current.name='M_RC2_Town'
    m.materials.append(current)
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
roof=(522,277,201,107)
desk=(888,256,106,49)
drape=(336,652,99,63)
def bench(x,y,z,w,d,h,top):
    cap(x,y,z+h,w,d,0,top)
    panel(x,y,z+h-8,w,8,timber)
    for dx in (0,w-7):
        side(x+dx,y,z+h-8,d,8,0,timber)
        for dy in (4,d-4):panel(x+dx,y+dy,z,7,h-6,timber,True)


wall=(521,416,180,93)
ledge=(132,826,155,87)
def slope(x,y,z,w,d,dx,dy,t):
    face(((x,y,z),(x+w,y,z+dx),(x+w,y+d,z+dx+dy),(x,y+d,z+dy)),t)
def home(i,big,existing='',family=False):
    w,d=((234,257) if existing=='Cistern' else (272,336)) if existing else ((222,435) if big else (170,316))
    W,D=w+16,d+14
    tag=existing or ('Long' if big else 'Row')+['Loom','Kiln','Hide','Gear'][i]
    # Complete shell with opaque wall backing under all irregular cutout trims.
    front=panels[('Long front ' if big else 'Row front ')+str(i)]
    panel(-W,-10,0,2*W,202,wall)
    panel(-W,-13,-2,2*W,307 if big else 289,front)
    panel(-W,D,0,W*2,216,wall)
    panel(-W,D+1,0,W*2,278,(4+240*(i%2),116,224,108))
    for sign in (-1,1):
        side(sign*W,-10,0,D+10,216,0,wall)
        side(sign*(W+1),3,0,D-2,222,0,(404 if (sign>0)==(i%2==0) else 300,228,100,118))
        side(sign*(W+2),48,20,D*.36,155,5,(158,236,116,89))
        side(sign*(W+2),D*.57,0,D*.4,126,0,(4,228,116,98))
        panel(sign*W-9,-15,0,15,213,timber,True)
        side(sign*(W+3),0,188,D,11,6,timber)
    cap(-W-2,-11,206,W*2+4,D+14,0,ledge)
    # Two overlapping sheets on a collapsed truss. All seams, rivets and chips are painted.
    for half in (0,1):
        x=-W-10+half*(W+2)
        z=236 if half==i%2 else 211
        dx=-23 if z>220 else 23
        slope(x,-22,z,W+19,D+36,dx,12,panels[('Long sheet ' if big else 'Short sheet ')+str((i+half*2)%4)])
        slope(x,-18,z-6,W+18,D+30,dx,12,ledge)
        face(((x,-23,z-11),(x+W+19,-23,z+dx-11),(x+W+19,-23,z+dx),(x,-23,z)),timber)
    # Recessed rug door, short shade, broken rubble returns.
    panel(-48,-20,1,96,132,(4 if i%2==0 else 51,350,44,58))
    cap(-48,-57,1.9,96,39,0,(324,442,50,27))
    dx=(1 if i%2 else -1)*15
    slope(-93,-76,160,186,87,dx,19,panels['Shade '+str(i)])
    face(((-93,-77,149),(93,-77,149+dx),(93,-77,161+dx),(-93,-77,161)),timber)
    for x in [-90,86]:panel(x,-72,0,8,158+(dx if x>0 else 0),timber,True)
    panel(-W-16,-25,-1,W-66,47,(4,426,124,35))
    panel(W-89,-32,0,107,56,(134,426,92,43))
    if i==3:panel(W-97,-38,0,80,173,(400,350,81,128))
    if i==1:panel(-W,-42,0,84,62,(252,350,60,36))
    if i==0:panel(-W,-46,72,113,85,(98,350,84,72))
    if i==2:panel(W-101,-44,0,98,64,(300,350,60,36))
    if not existing and not family:emit('House'+tag)
    else:start()
    # Room and exterior are mutually exclusive in the field view.
    cap(-w,0,1.4,w*2,d,0,(4+i*254,639,244,176))
    panel(-w,d,0,w*2,198,(4+254*i,519,244,111))
    for sign in (-1,1):
        x=sign*w
        face(((x,0,0),(x,d,0),(x,d,166),(x,0,48)),wall)
        side(x-sign,0,40,d,10,118,timber)
        panel(x-5,d-5,0,10,173,timber,True)
        hull(x,d/2,70,14,d,148)
        hull(sign*(w+57)/2,1,75,w-57,16,158)
    hull(0,d,85,w*2,16,180)
    if existing=='Drones':
        # Four service stations. Preserve the drone actors (and their
        # interaction spheres) at the coordinates used by CompleteCamp.
        # The ribbed twins are painted on the exterior workshop sheet.
        for cx,cy,h in [(-185,60,34),(-5,268,49)]:
            panel(cx-35,cy-20,2,70,h+9,(252,350,30,36))
            panel(cx-32,cy+19,2,64,h-2,(252,355,30,31))
            for s in (-1,1):side(cx+30*s,cy-17,2,35,h-5,0,(256,367,16,16))
            cap(cx-32,cy-19,h,64,38,0,(186,386,62,24))
            hull(cx,cy,h/2,58,34,h)
        for cx,cy in [(-165,247),(110,122)]:
            bench(cx-69,cy-26,2,138,52,40,desk)
            panel(cx-69,cy-27,2,138,40,(186,364,62,18))
            for x in [cx-61,cx+43]:
                panel(x,cy+16,42,19,18,(252,350,15,18))
            hull(cx,cy,21,132,46,42)
        # Spools and a wiring board on the return wall, off the main aisle.
        bench(138,d-69,2,122,54,45,desk)
        panel(138,d-69,2,122,44,(186,364,62,18))
        panel(153,d-30,47,74,39,(252,350,60,36))
        hull(199,d-42,24,120,49,47)
        emit('RoomDrones')
        return
    bed=-w+9 if i%2 else w-77
    bench(bed,d-152,2,68,121,21,(808,256,72,119))
    panel(bed,d-32,3,68,38,ledge)
    x=w-120 if i%2 else -w+9
    bench(x,d-68,1,113,49,47,desk if i%2==0 else (888,307,88,39))
    panel(x,d-68,1,113,42,(186,364,62,18))
    if family:
        # Airloft's clear landing space is flanked by parts bins.
        for off in (0,95):panel(x+off,d-38,48,18,15,(252,350,60,36))
        bench(bed,13,1,68,119,21,(808,256,72,119))
        panel(bed,132,2,68,37,ledge)
        hull(bed+34,213,12,68,400,24)
        hull(x+57,d-43,24,112,48,46)
        hull(5,d-101,16,102,44,32)
    else:panel(x+4,d-37,48,62,36,(252,350,60,36))
    if big:bench(bed,d-288,1,68,123,21,(808,256,72,119))
    side(-w+2 if i%2 else w-2,d-142,73,121,69,0,(98,350,84,72))
    if not existing:cap(-32,54,2.3,64,64,0,(738,256,65,64))
    else:
        hull(bed+34,d-91,22,68,121,44)
        if existing=='Cistern':panel(-60,d-42,0,122,86,(252,350,60,36))
    emit('RoomAugustus' if family else 'Room'+tag)
home(0,True,family=True)
for i in range(4):
    home(i,False)
    home(i,True)
home(0,False,'Widow')
home(3,False,'Drones')
home(1,False,'Cistern')
for i in range(2):
    cap(-137,-68,13,274,136,0,ledge)
    for y in (-68,68):panel(-137,y,-1,274,16,(130,824,160,20))
    for x in (-137,137):side(x,-68,-1,136,16,0,(130,824,160,20))
    for k in range(3):
        n=(i*2+k)%4
        panel(-131+k%2*5,41-42*k,12,260,57+(2-k)*5,(514+245*(n%2),824+92*(n//2),224,83))
    hull(0,0,17,273,132,38)
    emit('FlowerBed'+str(i))
# A two-cell-wide adit recessed into the native terrain.
panel(-100,111,-2,200,203,(369,823,130,119))
hull(0,110,97,193,16,198)
cap(-83,-398,1.8,166,514,0,(4,824,110,142))
for x in (-98,98):
    side(x,-11,0,124,193,0,ledge)
    panel(x-12,-11,0,24,199,timber,True)
    hull(x,-6,99,25,16,199)
cap(-128,-43,188,256,61,8,roof)
panel(-130,-45,169,260,24,timber)
panel(-133,-48,157,266,86,(761,406,170,54))
emit('Adit')
(out/'TownGeometry.json').write_text(json.dumps(meta))
print(meta)
for img in bpy.data.images:
    if img.packed_file:img.filepath="//"+Path(img.filepath).name
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Town.blend'))

