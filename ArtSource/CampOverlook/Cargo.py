"""Build the camp props and windmill kit after painting Cargo.lua in Aseprite."""
from pathlib import Path
exec((Path(__file__).parent/'Model.py').read_text(encoding='utf-8-sig'))
atlas=json.loads((out/'CargoUV.json').read_text())
material=bpy.data.materials.new('Cargo')
material.use_nodes=True
nodes=material.node_tree.nodes
links=material.node_tree.links
shader=nodes.get('Principled BSDF')
def sheet(suffix,y):
    n=nodes.new('ShaderNodeTexImage')
    n.image=bpy.data.images.load(str(out/('T_RC2_Cargo'+suffix+'.png')))
    if suffix:n.image.colorspace_settings.name='Non-Color'
    n.interpolation='Closest';n.location=(-720,y);n.image.pack()
    return n
art=sheet('',270);relief=sheet('_N',-20);warmth=sheet('_E',-350)
links.new(art.outputs['Color'],shader.inputs['Base Color'])
links.new(art.outputs['Alpha'],shader.inputs['Alpha'])
shader.inputs['Roughness'].default_value=.87
material.surface_render_method='DITHERED'
nm=nodes.new('ShaderNodeNormalMap');nm.location=(-250,-70)
links.new(relief.outputs[0],nm.inputs['Color']);links.new(nm.outputs[0],shader.inputs['Normal'])
links.new(art.outputs[0],shader.inputs['Emission Color']);links.new(warmth.outputs[0],shader.inputs['Emission Strength'])

regions=[]
def unwrap_court(m,surf,blue):
    m.materials.append(material)
    assert len(regions)==len(m.polygons)
    for poly,(key,uv) in zip(m.polygons,regions):
        x,y,w,h=atlas[key]
        for j,(a,b) in zip(poly.loop_indices,uv):
            surf.data[j].uv=((x+.46+a*(w-.92))/512,1-(y+.46+b*(h-.92))/512)
    for uv in blue.data:uv.uv=(0,2)  # Court.ush uses the painted textures on these faces.
    regions.clear()

quad=[(0,1),(1,1),(1,0),(0,0)]
def panel(key,p,reverse=False,uv=quad):
    regions.append((key,[(1-u,v) if reverse else (u,v) for u,v in uv]))
    face(p,'ffffff')
def card(key,l,r,b,h,flip=False):
    panel(key,[(*l,b),(*r,b),(*r,b+h),(*l,b+h)],flip)
def front(key,x,y,z,w,h,flip=False):
    card(key,(x-w/2,y),(x+w/2,y),z,h,flip)
def solid(key,x,y,z,w,d,h,top='Lid'):
    l,r=x-w/2,x+w/2;b,t=y-d/2,y+d/2
    p=[(l,b),(r,b),(r,t),(l,t)]
    for i,j in enumerate(p):card(key,j,p[(i+1)%4],z,h)
    panel(top,[(a,b,z+h) for a,b in p])
    panel(top,[(a,b,z) for a,b in p[::-1]])

# The lathe supplies the silhouette. Staves, bands and seams are paint.
def vessel(side,lid,x,y,profile,segments=16):
    height=profile[-1][0]-profile[0][0]
    def point(j,level):
        z,r=level
        a=2*pi*j/segments+pi*.5
        return x+r*cos(a),y+r*sin(a),z
    for i in range(segments):
        l,r=i/segments,(i+1)/segments
        for lo,hi in zip(profile,profile[1:]):
            t=(profile[-1][0]-hi[0])/height
            b=(profile[-1][0]-lo[0])/height
            panel(side,[point(i,lo),point(i+1,lo),point(i+1,hi),point(i,hi)],uv=[(l,b),(r,b),(r,t),(l,t)])
        z,rad=profile[-1]
        p=[(x,y,z),point(i,profile[-1]),point(i+1,profile[-1])]
        panel(lid,p,uv=[(.5+(u-x)/rad*.5,.5-(v-y)/rad*.5) for u,v,z in p])

def surface(key,x,y,z,w,d):
    panel(key,[(x+i*w/2,y+j*d/2,z) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]])

def crock(x,y,r=1):
    vessel('Aged clay','Mouth',x,y,[(z*r,a*r) for z,a in
        ((0,17),(5,20),(33,29),(46,27),(55,17),(61,14),(64,18),(70,18))])

start()
vessel('Cask','Boards',0,0,[(0,26),(4,27),(17,30),(32,31),(47,30),(61,27),(64,27)])
hull(0,0,32,52,52,64)
emit('Cask')
vessel('Bucket','Mouth',0,0,[(0,13),(30,17),(33,18)])
front('Handle',0,0,26,34,26)
hull(0,0,16,29,29,33)
emit('Pail')
crock(0,0)
hull(0,0,34,47,47,68)
emit('Amphora')
solid('Slats',0,0,0,54,54,54,'Lid')
solid('Lid',8,-5,54,43,43,43,'Slats')
crock(52,-23,.69)
hull(0,0,46,53,53,92)
hull(52,-23,22,33,33,44)
emit('Stores')
vessel('Bucket','Boards',0,0,[(32,21),(40,23)])
for i in range(3):
    t=2*pi*i/3
    solid('Shaft',15*cos(t),15*sin(t),0,7,7,33,'Lid')
hull(0,0,20,35,35,40)
emit('Stool')

# A painted wagon box, a recessed mineral bed and torn silhouettes of the
# load. The tire and spokes are cut out of one sprite on each side.
solid('Wagon',0,0,30,116,77,49,'Ore bed')
for s in (-1,1):
    front('Spokes',-4,s*49,0,69,69,s>0)
    surface('Rim',0,s*36.5,79.7,116,6)
    panel('Rim',[(s*x,y,79.75) for x,y in [(52,-36),(58,-36),(58,36),(52,36)]],uv=[(0,0),(0,1),(1,1),(1,0)])
    for i in (-1,1):

        panel('Shaft',[(47,s*34+i*4,29),(156,s*34+i*4,4),(156,s*34+i*4,13),(47,s*34+i*4,38)])
    for l in (0,9):
        panel('Shaft',[(47,s*34-4,29+l),(156,s*34-4,4+l),(156,s*34+4,4+l),(47,s*34+4,29+l)])
    card('Lid',(156,s*34-4),(156,s*34+4),4,9)
    hull(105,s*34,19,100,8,30)
front('Ore A',0,17,74,106,35)
front('Ore B',0,-8,74,109,29)
front('Ore A',1,-28,74,104,21,True)
for s in (-1,1):
    card('Ore B',(s*37,-32),(s*37,32),75,23,True)
hull(0,0,46,116,93,92)
emit('OreCart')

# The main mast, vane and drive belts are fixed to the stone plinth.
# Model and actor coordinates are relative to the axle's ground projection.
solid('Footing',37,0,0,234,94,27,'Plinth')
solid('Footing',11,-56,0,70,18,13,'Plinth')
for y in (19,-16):
    front('Trestle',0,y,27,146,255)

front('Vane',90,7,245,181,64)
front('Belts',49,-22,54,130,226)
solid('Panel',104,-3,27,86,62,74,'Panel')
front('Alternator',104,-34.15,27,86,74)
solid('Panel',98,-6,101,43,19,10,'Panel')
hull(37,0,54,231,88,109)
hull(0,0,175,73,40,143)
emit('Windpump')
front('Wind rotor',0,0,-128,256,256)
emit('Rotor')
front('Flywheel',0,0,-24,48,48)
emit('Flywheel')

# The station is one camera-facing cutout. Its collision only covers the
# switchbox and feet. The feeder mast and both cables are flat artwork.
front('Relay station',0,0,0,78*1.7,144*1.7)
hull(0,0,70,100,31,140)
emit('Relay')
for name,line,end in [('Feeder','Twin service line',365-38.25),
                      ('FeederEast','Long service line',-375+38.25)]:
    front('Feeder mast',135,-.25,54*1.7,30*1.7,90*1.7)
    front(line,(135+end)/2,0,84*1.7,abs(end-135),60*1.7)
    emit(name)
(out/'CargoGeometry.json').write_text(json.dumps(meta,indent=2)+'\n')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Cargo.blend'),compress=True)
