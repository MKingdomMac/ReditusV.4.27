"""Run in Blender after Court.lua. Measurements in cm, +Y becomes north in Unreal."""
from pathlib import Path
exec((Path(__file__).parent/'Craft.py').read_text(encoding='utf-8-sig'))
atlas=json.loads((out/'CourtUV.json').read_text())
regions={}
panels=json.loads((out/'TradesUV.json').read_text())
def painted(name,base):
    material=bpy.data.materials.new(name)
    material.use_nodes=True
    nodes=material.node_tree.nodes
    links=material.node_tree.links
    shader=nodes.get('Principled BSDF')
    def sheet(suffix,linear,y):
        n=nodes.new('ShaderNodeTexImage')
        n.image=bpy.data.images.load(str(out/(base+suffix+'.png')))
        if linear:n.image.colorspace_settings.name='Non-Color'
        n.interpolation='Closest';n.location=(-730,y);n.image.pack()
        return n
    art=sheet('',False,270);relief=sheet('_N',True,-20);warmth=sheet('_E',True,-350)
    links.new(art.outputs['Color'],shader.inputs['Base Color'])
    links.new(art.outputs['Alpha'],shader.inputs['Alpha'])
    shader.inputs['Roughness'].default_value=.87
    material.surface_render_method='DITHERED'
    nm=nodes.new('ShaderNodeNormalMap');nm.location=(-250,-70)
    links.new(relief.outputs[0],nm.inputs['Color']);links.new(nm.outputs[0],shader.inputs['Normal'])
    links.new(art.outputs[0],shader.inputs['Emission Color']);links.new(warmth.outputs[0],shader.inputs['Emission Strength'])
    return material
material=painted('CourtPaint','T_RC2_Court')
trades=painted('TradesPaint','T_RC2_Trades')

def unwrap_court(m,surf,blue):
    fit=m.name in ('SM_RC2_GreatTower','SM_RC2_GreatPortal','SM_RC2_PriestHouse')
    # The existing FBX slot and lantern section names must survive reimport.
    other,paint=(material,trades) if fit else (trades,material)
    other.name='CourtTrim' if fit else 'TradesPaint'
    paint.name='CourtPaint'
    size=2048 if fit else 1024
    if len(m.materials):m.materials[0]=paint
    else:m.materials.append(paint)
    for index,(key,tex) in regions.items():
        if key in panels:
            assert fit
            x,y,w,h=panels[key]
        else:
            x,y,w,h=atlas[key]
            if fit:y+=1024
        poly=m.polygons[index]
        assert len(poly.loop_indices)==len(tex)
        for j,(u,v) in zip(poly.loop_indices,tex):
            surf.data[j].uv=((x+.46+u*(w-.92))/size,1-(y+.46+v*(h-.92))/size)
            # Negative emission coordinates identify atlas faces. Preserve roof props.
            blue.data[j].uv=(0,2)
    regions.clear()

quad=((0,1),(1,1),(1,0),(0,0))
def panel(key,p,uv=quad):
    regions[len(faces)]=(key,uv)
    face(p,'ffffff')
def card(key,x,y,z,w,h,lean=0):
    panel(key,[(x-w/2,y,z),(x+w/2,y,z),(x+w/2,y+lean,z+h),(x-w/2,y+lean,z+h)])
def edge(key,x,y,z,d,h):
    panel(key,[(x,y-d/2,z),(x,y+d/2,z),(x,y+d/2,z+h),(x,y-d/2,z+h)])
def solid(key,x,y,z,w,d,h,front=None,cap=None,cover=None,well=False,tier=None):
    # Bottom elevation z. Six faces independent of the number of painted bricks.
    l,r=x-w/2,x+w/2;b,t=y-d/2,y+d/2
    vertical=('Face' if key=='Ashlar' else 'Quoin')+str(tier) if tier else key
    card(front or vertical,x,b,z,w,h)
    panel(vertical,[(r,t,z),(l,t,z),(l,t,z+h),(r,t,z+h)])
    for sign in (-1,1):
        a=x+sign*w/2
        v=key
        if key=='Oak' and h>d:v=('Oak',0,.09)
        if isinstance(v,tuple):
            panel(v[0],[(a,y-sign*d/2,z),(a,y+sign*d/2,z),(a,y+sign*d/2,z+h),(a,y-sign*d/2,z+h)],((.1,0),(.1,1),(.8,1),(.8,0)))
        else:panel(cover or key,[(a,y-sign*d/2,z),(a,y+sign*d/2,z),(a,y+sign*d/2,z+h),(a,y-sign*d/2,z+h)])
    # Leave a continuous vertical opening through the cornice, cap and
    # upper storey. Keep the outside walls and their painted UVs intact.
    spans=[(l,r,b,t)]
    if well:
        spans=[(l,-95,b,t),(75,r,b,t),(-95,75,b,180),(-95,75,562,t)]
    for x0,x1,y0,y1 in spans:
        panel(cap or key,[(x0,y0,z+h),(x1,y0,z+h),(x1,y1,z+h),(x0,y1,z+h)])
        panel(cap or key,[(x0,y1,z),(x1,y1,z),(x1,y0,z),(x0,y0,z)])
def upright(x,y,z,w,d,h):
    solid('Oak',x,y,z,w,d,h)
    for i in (len(faces)-6,len(faces)-5):
        regions[i]=('Oak',((.09,0),(.09,1),(.86,1),(.86,0)))
def roof(x,y,z,w,d,h,key):
    # A single plane per slope and separate edge boards. All shingles share the surface.
    for s in (-1,1):
        a,c=x-w*.5,x+w*.5;b=y+s*d*.5
        panel(key,[(a,b,z),(c,b,z),(c,y,z+h),(a,y,z+h)])
        solid('Oak',x,b,z-9,w+3,8,9)
        for xx in (a,c):
            beam((xx,b,z+1),(xx,y,z+h+1),6,'663425')
        panel('Wood rail',[(x+s*(w/2-2),y-d/2,z-5),(x+s*(w/2-2),y+d/2,z-5),(x+s*(w/2-2),y,z+h)],((0,1),(1,1),(.5,0)))
    solid('Oak',x,y,z+h-3,w+9,11,9)
def wheel(key,r1,r2,z,scale=1):
    for i in range(24):
        aa=[i*pi/12,(i+1)*pi/12]
        pairs=[(a,r) for a,r in ((aa[0],r1),(aa[0],r2),(aa[1],r2),(aa[1],r1))]
        if r1==0:pairs=pairs[:3]
        panel(key,[(cos(a)*r,sin(a)*r,z) for a,r in pairs],[(.5+.49*cos(a)*r/r2*scale,.5-.49*sin(a)*r/r2*scale) for a,r in pairs])
def bandwall(key,r,z,h):
    for i in range(24):
        a=i*pi/12;b=(i+1)*pi/12
        u=i%12/12;v=u+1/12
        panel(key,[(r*cos(t),r*sin(t),k) for t,k in ((a,z),(b,z),(b,z+h),(a,z+h))],((u,1),(v,1),(v,0),(u,0)))
# Wrought iron brackets, a slatted back and a slatted seat.
solid('Oak',0,-1,39,143,43,6,cap='Bench seat')
card('Bench back',0,18,45,143,45,8)
for x in (-61,61):
    edge('Cast feet',x,0,0,58,88)
    # The near-side foot also has width from the front.
    for y,s in ((-17,1),(14,-1)):
        beam((x,y-s*5,2),(x,y+s*4,41),4,'251725')
    beam((x,18,43),(x,26,87),5,'2c1921')
    beam((x,-17,42),(x,-20,60),4,'311f21')
    beam((x,-20,60),(x,21,56),4,'533330')
solid('Oak',0,26,87,144,6,5)
# Match a roughly 65 cm field sprite. Seat 23 cm, rail 47 cm.
pts[:]=[(x*.73,y*.70,z*.51) for x,y,z in pts]
hull(0,0,12,101,30,24)
emit('CourtBench')
# Enclosure. Only one wall volume and an iron cutout per span.
for w,name in [(185,'ShortWall'),(246,'CourtWall')]:
    solid('Brick',0,0,0,w,25,38)
    solid('Coping',0,0,38,w,29,7)
    card('Iron',0,0,44,w-13,44)
    for s in (-1,1):
        x=w*.5*s
        solid('Pillar',x,0,0,23,28,85)
        solid('Coping',x,0,85,29,34,8)
        card('Finial',x,0,93,18,27)
        edge('Finial',x,0,93,18,27)
    hull(0,0,41,w,22,82)
    emit(name)
# Curved stone lip, one texture strip per half of the well.
bandwall('Brick',68,0,46);bandwall('Brick',52,29,26)
bandwall('Coping',74,46,10)
wheel('Ripple',0,53,36)
for i in range(24):
    a=i*pi/12;b=(i+1)*pi/12;u=(i%8)/8;v=u+.125
    panel('Coping',[(r*cos(t),r*sin(t),56) for t,r in ((a,74),(b,74),(b,52),(a,52))],((u,1),(v,1),(v,.5),(u,.5)))
for s in (-1,1):
    upright(s*66,0,32,16,15,130)
    beam((s*66,0,123),(s*34,0,158),8,'572a22')
    beam((s*66,0,125),(s*66,-43,159),7,'713723')
    beam((s*66,0,125),(s*66,43,159),7,'713723')
    solid('Oak',s*66,0,151,13,123,9)
solid('Oak',0,0,102,178,13,20,'Windlass')
rod(0,-8,36,72,1.72,'d5a35c')
beam((90,0,112),(90,0,87),5,iron);box(96,0,88,15,5,6,wood)
roof(0,0,164,211,131,42,'Canopy')
card('Pail',42,-51,55,37,44)
hull(0,0,44,119,118,90)
emit('CourtWell')
# Two bays, the recessed chapel hall, and the original 7 collision volumes.
for s in (-1,1):
    x=267*s
    solid('Limewash',x,272,0,315,394,313,'West wing' if s<0 else 'East wing')
    hull(x,272,152,313,394,320)
    for z in [160,304]:solid('Oak',x,272,z,319,406,9)
    roof(x,271,316,353,465,92,'Slate')
    solid('Pillar',x+s*120,416,343,45,48,125)
    solid('Brick',x+s*120,416,467,57,60,12)
    for yy in (92,275,451):upright(s*423,yy,0,12,12,310)
    for k in (-1,1):
        for z in (59,188):solid('Oak',x+k*74,69,z,97,21,7)
solid('Limewash',0,245,0,250,490,342,'Hall')
hull(0,245,165,248,490,336)
for s in (-1,1):
    lantern(83*s,-31,99,1.13)
    beam((83*s,-2,148),(83*s,-36,148),4,iron)
for i in range(4):
    solid('Riser',0,-23-i*24,0,221+13*i,26,33-i*8,cap='Coping')
    hull(0,-23-i*24,16-4*i,221+13*i,24,32-8*i)
roof(0,243,345,294,534,113,'Slate')
card('Gable',0,-31,330,302,151)
solid('Oak',0,-38,181,248,87,10,cap='Wood rail')
card('Balcony',0,-80,188,249,53)
for s in (-1,1):
    for z in (190,235):solid('Oak',s*119,-38,z,8,75,7)
    upright(s*119,-76,186,10,10,60)
    beam((s*104,-6,136),(s*104,-73,186),10,'482221')
    card('Banner',s*91,-87,156,43,78)
emit('PriestHouse')

# The tower walls use broad UV panels. Keep the angular parapet and east stair opening.
for tier,(z,top) in enumerate([(0,303),(303,620),(620,1025),(1025,1247)],1):
    solid('Ashlar',0,306,z,620,604,top-z,well=top==1247,tier=tier,cover='Flank'+str(tier))
    for s in (-1,1):
        for yy in (10,601):solid('Lintel',298*s,yy,z,66,59,top-z,tier=tier,cover='Return'+str(tier))
for z in (303,620,1025,1218):
    solid('Brick',0,306,z-29,659,657,28,well=z==1218)
    solid('Coping',0,306,z-11,691,691,27,well=z==1218)
    solid('Riser',0,306,z+16,696,696,9,well=z==1218)
for s in (-1,1):
    for z in (37,345):
        card('Lancet',s*200,-17,z,145,247)
        solid('Riser',s*200,-22,z-7,145,41,15)
for j,z in enumerate((720,901,1087)):
    for i,x in enumerate((-185,-62,62,185)):
        card('Boarded' if (j,i) in ((0,0),(1,3),(2,3)) else 'Loft',x,-14,z-5,83,111)
    for s in (-1,1):
        for y in (169,440):edge('Loft',s*316,y,z-5,83,111)
# The top storey is still open. The low slab catches missed jumps.
# TowerWorks carries the partial upper floor, masonry and timber staging.
solid('Ashlar',0,304,1239,600,580,9,cap='Wood rail',well=True)
tower=(out/'GreatTower.py').read_text(encoding='utf-8-sig')
exec(tower[tower.index('# The terrace, stair tower'):tower.index('# A separate leaded-glass')])
# Glass and stone tracery share one painted island, with a separate lead mask.
card('Rose',0,-28,324,286,286)
solid('Lintel',0,-16,0,253,38,264)
solid('Recess',0,-37,9,183,5,221)
for s in (-1,1):
    solid('Pillar',113*s,-23,0,38,52,242)
    def leaf(u,z):return (s*(91-.72*u),-44-.694*u,z)
    panel('Oak door',[leaf(0,9),leaf(83,9),leaf(83,230),leaf(0,230)])
    beam(leaf(83,9),leaf(83,229),5,'3d1e1f')
solid('Coping',0,-26,234,278,56,32)
solid('Riser',0,-35,0,215,69,11)
hull(0,-63,113,212,102,233)
emit('GreatPortal')
(out/'CourtGeometry.json').write_text(json.dumps(meta))
for ob in scene.objects:
    if ob.name.startswith('UCX'):continue
    part=ob.name.removeprefix('SM_RC2_')
    x,y={'GreatTower':(1650,1583),'GreatPortal':(1650,1583),'PriestHouse':(0,1660),'CourtWell':(0,1025),'CourtBench':(-341,1092),'CourtWall':(-476,665),'ShortWall':(-263,665)}[part]
    ob.location=(x*.01,y*.01,2 if part.startswith('Great') else 0)
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        area.spaces.active.shading.color_type='TEXTURE'
        area.spaces.active.region_3d.view_distance=21
        area.spaces.active.region_3d.view_location=(5,12,2)
bpy.ops.object.select_all(action='DESELECT')
for img in bpy.data.images:
    if img.packed_file:img.filepath="//"+Path(img.filepath).name
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Court.blend'))

