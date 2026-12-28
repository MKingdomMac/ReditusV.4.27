"""Blender 4.5 batch. Gate, stockade and tower details in centimetres.
Use the CampSouth origin for the wall and the Great Tower origin for the
roof. Blender +Y points north. Run SouthGate.lua in Aseprite first.
"""
from pathlib import Path
exec((Path(__file__).parent/'Model.py').read_text(encoding='utf-8-sig'))
atlas=json.loads((out/'SouthGateUV.json').read_text())
material=bpy.data.materials.new('SouthGate')
material.use_nodes=True
nodes=material.node_tree.nodes
links=material.node_tree.links
shader=nodes.get('Principled BSDF')
def sheet(suffix,y):
    n=nodes.new('ShaderNodeTexImage')
    n.image=bpy.data.images.load(str(out/('T_RC2_SouthGate'+suffix+'.png')))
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
def solid(key,x,y,z,w,d,h,top='Crown'):
    l,r=x-w/2,x+w/2;b,t=y-d/2,y+d/2
    p=[(l,b),(r,b),(r,t),(l,t)]
    for i,j in enumerate(p):card(key,j,p[(i+1)%4],z,h)
    panel(top,[(a,b,z+h) for a,b in p])
    panel(top,[(a,b,z) for a,b in p[::-1]])

start()
# Threshold has no collision. The native ground and both overlap events remain intact.
panel('Threshold',[(-352,-252,2.55),(352,-252,2.55),(352,252,2.55),(-352,252,2.55)])
for s in (-1,1):
    x=s*406
    solid('Pedestal',x,0,-5,130,125,69)
    solid('Trim',x,0,64,122,120,14)
    solid('Gatepost',x,0,78,104,100,168)
    solid('Trim',x,0,246,124,119,19)
    solid('Trim',x,0,265,103,99,10)
    hull(x,0,132,123,118,274)
    front('Sun pennant',x,-65,89,79,155)
    front('Arm',s*313,-19,158,93,75,s>0)
    front('Lantern',s*288,-21,137,66,66)
    # Open outwards. Use a masked plane for the pierced grille over the solid plate.
    x0,y0=s*346,-12
    dx,dy=-s*179,-292
    d=math.hypot(dx,dy)
    a=atan2(dy,dx)
    def leafpos(t,side):return x0+t*dx-side*dy/d,y0+t*dy+side*dx/d
    for dist in (-7,7):
        l,r=leafpos(0,dist),leafpos(1,dist)
        if dist>0:l,r=r,l
        card('Outer gate',l,r,6,211,dist>0)
    for t in (.021,.966):
        card('Edge',leafpos(t,-7),leafpos(t,7),6,190)
    for z in (136,179):
        panel('Trim',[(*leafpos(i,j),z) for i,j in ((0,-7),(1,-7),(1,7),(0,7))])
    hull(*leafpos(.5,0),103,d,15,198,a)
    # Close the outer edge of the doorway beyond the width of the exit trigger.
    card('Stockade 0' if s<0 else 'Stockade 2',(s*450,16),(s*1030,-4),-4,169)
    hull(s*740,6,76,588,23,162,atan2(-20,580*s))
    for i in (530,786,1014):
        y=16-(i-450)*20/580
        front('Brace',s*i,y-7,-6,35,186 if i==786 else 170)
emit('SouthGate')

# Long sides have separate bounds for culling. They step back just past the
# road, then run beyond the walk limits at X = +/-3960. One hull per span.
for s,label in ((-1,'West'),(1,'East')):
    path=[(1023,-4),(1280,-293),(1850,-312),(2400,-294),(2960,-310),(3535,-300),(4090,-317)]
    for i,((x0,y0),(x1,y1)) in enumerate(zip(path,path[1:])):
        l=(s*x0,y0);r=(s*x1,y1)
        a=atan2(y1-y0,s*(x1-x0))
        width=math.dist(l,r)
        key='Stockade '+str(((i+1)*s)%3)
        h=[159,169,147,164,158,170][i]
        card(key,l,r,-5,h,s<0)
        hull((l[0]+r[0])/2,(y0+y1)/2,76,width+8,24,162,a)
        for k in range(2 if i else 1):
            f=k*.5
            x=l[0]+(r[0]-l[0])*f;y=y0+(y1-y0)*f-8
            front('Brace',x,y,-6,32,h+9+k*8)
    emit('South'+label+'Stakes')
# A matching lamp standard with a double-sided painted pennant. The old
# radial model and its individual sun rays are retired with this mesh.
solid('Pedestal',0,0,-1,40,36,25)
solid('Trim',0,0,24,32,31,8)
solid('Brace',0,0,30,13,13,154)
solid('Wing joist',0,0,155,78,9,9)
front('Sun pennant',-24,-6,81,38,75)
front('Lantern',26,-7,100,57,57)
emit('TrailLamp')

# Both meshes use the tower threshold for their origin. The roof sits at
# 1304. A 170 cm well passes through the four shoulders in Court.py.
def horizontal(key,x,y,z,w,d,flip=False):
    panel(key,[(x-w/2,y-d/2,z),(x+w/2,y-d/2,z),(x+w/2,y+d/2,z),(x-w/2,y+d/2,z)],flip)

def timber_span(a,b,width,depth=None,key='Wing joist'):
    # A diagonal beam with the painted grain along the long axis.
    depth=depth or width
    along=V(b)-V(a)
    u=along.normalized()
    across=(Z.cross(u) if abs(u.z)<.995 else X).normalized()*width/2
    up=u.cross(across).normalized()*depth/2
    corners=[across-up,across+up,-across+up,-across-up]
    for k,c in enumerate(corners):
        t=corners[(k+1)%4]
        panel(key,[V(a)+c,V(b)+c,V(b)+t,V(a)+t])
    for end,order in ((a,corners[::-1]),(b,corners)):
        panel('Wing deck',[V(end)+c for c in order])

def post(x,y,z0,z1,w=14):
    solid('Brace',x,y,z0,w,w,z1-z0,'Wing deck')

# Real steps over a continuous inclined hull. The centres of the treads
# coincide with the slope. A player can turn back midway without snagging.
cx=-10
z0=1304
count,run,drop=12,26,13
start_y=180
end_y=start_y+run*count
bottom=z0-count*drop
pitch=-atan2(drop,run)
half=7
hull(cx,(start_y+end_y)/2+half*sin(pitch),(z0+bottom)/2-half*cos(pitch),
     160,count*math.hypot(run,drop)+1,2*half,pitch=pitch)
for k in range(count):
    y=start_y+(k+.5)*run
    z=z0-(k+.5)*drop
    solid('Shaft dark',cx,y,z-drop,158,run,drop,'Tread '+str(k//3))
for j in range(3):
    horizontal('Tread 3',cx,504+j*23,bottom+.3,162,23,j%2==0)
front('Shaft dark',cx,561,bottom-8,170,164)
front('Shaft dark',cx,517,bottom+5,165,135)
for i in range(3):
    y1=start_y+i*127
    for x in (-94,74):
        card('Well lining',(x,y1),(x,y1+127),bottom-6,162,i%2==1)
# Front edge, uprights and rails turn down into the well. The two sides
# of the landing stay separate from the player's path to each chest.
for sign in (-1,1):
    x=cx+sign*73
    timber_span((x,start_y,z0-14),(x,end_y,bottom-14),13,24)
    timber_span((x,start_y,z0+50),(x,end_y,bottom+50),8,10)
    for k in range(4):
        z=z0-k*52
        post(x,start_y+k*104,z-13,z+57,10)
    for y in (186,354,520):post(cx+sign*94,y,1248,1369 if y==186 else 1358)
    for y in (270,437):
        timber_span((cx+sign*94,y-85,1345),(cx+sign*94,y+85,1345),9)
    hull(cx+sign*89,373,1290,22,379,300)
# The far treads vanish beneath a short deck into the next storey.
# Keep the end face below deck level. No freestanding portal or door.
hull(cx,564,1246,166,12,210)
solid('Wing joist',cx,535,1284,166,45,17,'Wing deck')
front('Lantern',-105,169,1316,51,51)
front('Lantern',50,478,1188,45,45)
front('Seal',430,28,66,50,50)
emit('RoofEntry')

# The upper courses stop on both sides of the stair. Only the left rear
# pier has reached the intended deck elevation. The rest is timber staging.
def platform(x0,x1,y0,y1):
    hull((x0+x1)/2,(y0+y1)/2,1276,x1-x0,y1-y0,56)
def board(x0,x1,y0,y1,flip=False):
    # A pair of planks shares each painted face. Vary their ends over
    # exposed ledgers so that the temporary walk has an uneven edge.
    width=x1-x0
    mid=(x0+x1)/2
    for y in (y0,y1):front('Wing joist',mid,y,1292,width,12,flip)
    for x in (x0,x1):card('Wing joist',(x,y0),(x,y1),1292,12)
    horizontal('Wing deck',mid,(y0+y1)/2,1304,width,y1-y0,flip)
    horizontal('Wing joist',mid,(y0+y1)/2,1292,width,y1-y0)
platform(-179,244,30,66)
platform(-275,244,66,180)
platform(-275,-95,180,562)
platform(75,244,180,562)
# Open framing on the south edge and between the split walkways.
for x in (-250,-155,-82,-16,70,117,192,234):
    solid('Wing joist',x,102,1248,18,203+(x%23),43,'Wing deck')
for i,(l,m,r) in enumerate([(-179,-90,84),(-256,-81,65),(-270,-78,71),(-278,-83,77)]):
    y=29+38*i
    for j,(x0,x1) in enumerate(((l,m),(m,r),(r,244))):
        board(x0+.7,x1-.7,y,y+36,(i+j)%2==1)
# The west turn at the sixth landing is an unbroken footway to the stair.
# One more flight leads to the launch point, 217 cm higher. The chest
# ledges and the lower bridge cannot be reached with the same jump.
for j in range(4):
    board(243,357,54+j*32,85+j*32,j%2==0)
hull(300,117,1294,112,128,20)
for y in (52,187):
    solid('Wing joist',300,y,1272,114,11,24,'Wing deck')
    hull(300,y,1322,112,11,128)
    solid('Wing joist',300,y,1354,119,8,7,'Wing deck')
    for x in (248,344):post(x,y,1294,1361,8)
# Below the jump a shorter, slack net returns the player to the lower deck.
horizontal('Catch net',300,486,1293,112,154)
hull(300,486,1283,112,154,18)
for y in (408,564):timber_span((243,y,1292),(357,y,1292),8)
# Parallel ledgers under the long runs. The staggered gaps reveal the
# lower structure. Neither path relies on individual plank collisions.
for x in (-261,-127,111,229):
    for y in (277,465):
        solid('Wing joist',x,y,1248,18,191,42,'Wing deck')
# Two running repairs interrupt the outer edges. Expose the lower beams
# between the ends of the short boards without interrupting either lane.
for y in (214,278,311,357):
    solid('Wing joist',-232,y,1257,92,14,23,'Wing deck')
for y in (227,279,346,402):
    solid('Wing joist',204,y,1258,84,14,24,'Wing deck')
timber_span((-258,205,1300),(-250,358,1300),21,8,'Tread 1')
timber_span((236,270,1300),(224,409,1300),18,8,'Tread 1')
for i in range(10):
    y=181+i*38
    if i<5:board([-272,-251,-224,-241,-266][i],-95,y,y+35,i%2==1)
    board(75,[243,235,242,217,209,231,239,236,241,244][i],y,y+36,i%2==0)
for y in (416,511):
    solid('Wing brick',-185,y,1248,180,94,56,'Wing flagstone')
# A partially laid end course, with shuttering boards still nailed in place.
def pier(x,y,w,d,height):
    n=max(1,round(height/86))
    for k in range(n):
        solid('Wing brick',x,y,1248+k*height/n,w,d,height/n,'Wing flagstone')
for x,y,h in [(-283,17,143),(-286,561,273),(267,560,188),(277,15,83)]:
    pier(x,y,60,61,h)
    hull(x,y,1248+h/2,60,61,h)
for x,h in [(-222,194),(-163,155),(-104,91),(-45,69),(14,64),(73,79),(132,118),(191,103),(231,139)]:
    pier(x,579,59,30,h)
for y,h in [(86,81),(161,96),(236,69),(311,84),(386,93),(461,144),(506,158)]:
    pier(-287,y,29,75 if y!=506 else 36,h)
hull(-287,293,1330,29,523,170)
hull(-4,577,1330,520,30,168)
front('Rods',-283,560,1512,48,88)
front('Rods',265,557,1426,48,89,True)
front('Rods',-286,18,1384,39,63,True)
# Low, incomplete rails beside the approach. Keep sightlines to the cache.
for x in (-248,-106,64,216):
    post(x,14,1246,1359+(x%13),12)
for x0,x1,h in [(-268,-102,1341),(-111,73,1334),(58,225,1344)]:
    timber_span((x0,13,h),(x1,13,h+4),9,11)
hull(0,16,1323,530,12,155)
front('Dustsheet',-30,7,1222,154,114)
for y in (201,330,451):
    post(253,y,1247,1360+(y%19),13)
for y in (262,341):
    timber_span((253,y-64,1346),(253,y+64,1346),9,10)
hull(256,297,1324,16,215,144)

# A projecting derrick lashed to the high west pier. The loaded sling
# hangs outside the footprint, clear of the player's path to the chest.
post(-304,530,1251,1552,23)
timber_span((-432,529,1523),(-190,529,1523),22,20)
timber_span((-354,528,1515),(-304,528,1439),16,18)
timber_span((-304,528,1556),(-417,528,1533),4,4)
front('Hoist',-414,516,1401,58,124)
solid('Wing joist',-414,515,1339,119,48,12,'Wing deck')
for i in range(3):
    solid('Wing joist',-414+(-1)**i*6,515,1351+i*11,142-i*9,38,11,'Wing deck')
for s in (-1,1):
    timber_span((-414+s*4,510,1412),(-414+s*53,490,1350),5)
front('Sun pennant',-343,510,1424,44,84)
front('Lantern',-246,505,1400,52,52)
hull(-304,529,1372,22,24,242)
# Rough scaffold picking up the far edge. Overhanging top rails and
# diagonal braces leave the treeline visible through three open bays.
for x,h in ((-185,1503),(-86,1494),(33,1559),(152,1571),(250,1520)):
    post(x,591,1316,h,16)
for l,r,z in ((-225,48,1465),(23,281,1500)):
    timber_span((l,569,z),(r,569,z+5),14,15)
for x,y,h in [(-186,-86,1457),(-86,33,1462),(33,152,1499),(152,249,1500)]:
    timber_span((x,581,1345),(y,581,h),9,10)
timber_span((153,579,1352),(34,579,1503),9,10)
front('Dustsheet',165,578,1362,151,111,True)
# Stacked boards, mortar and brick, coil and a small working light.
# The rough edge of the stack keeps the stair landing legible from above.
for i in range(4):
    solid('Wing joist',-20+(-1)**i*4,537,1304+i*9,148,35,9,'Wing deck')
hull(-10,541,1331,172,43,60)
front('Block yard',-22,529,1338,116,74)
panel('Ladder',[(37,490,1304),(90,490,1304),(37,554,1505),(-16,554,1505)])
front('Coil',53,493,1301,55,31)
front('Lantern',219,567,1358,49,49)
# Temporary timber lintel waiting on the west side. The posts and pile
# are along the edges, outside the treasure interactions.
for y in (227,353):post(-284,y,1290,1448 if y==353 else 1412,14)
timber_span((-285,216,1404),(-285,395,1407),12,12)
timber_span((-284,222,1314),(-284,346,1400),10,10)
front('Coil',-219,67,1302,57,32,True)
# Three isolated upper masonry piers. The ledges are more than two jump
# heights above the walking route. The open sides remain clear for takeoff.
# A landing has a single bevelled footprint painted in flagstone. Its
# unfinished shaft protrudes only along the side opposite the jump.
def ledge(x,y,top,sign,frontier=False):
    # Allow 2m of landing width. The outside pier and stock sit behind
    # the chest. Keep a clear 118 cm strip in front of it.
    # An undershoot must have a walk-out beside the descending stair rail.
    # Keep the cap and jump targets fixed. Narrow only the near pier shaft.
    u=x+sign*(65 if frontier else 30)
    width=68 if frontier else 95
    v=y+30
    for k in range(3):
        z=1304+(top-1326)*k/3
        solid('Wing brick',u,v,z,width,95,(top-1326)/3,'Wing flagstone')
    hull(u,v,(1304+top-22)/2,width,95,top-1326)
    for s in (-1,1):
        timber_span((x+s*52,y-56,top-49),(x+s*52,y+71,top-49),12,14)
        timber_span((x+s*52,y-9,top-120),(x+s*52,y-64,top-49),10,12)
    for j in (-1,1):
        solid('Wing joist',x,y+42*j,top-41,191,14,19,'Wing deck')
    # Eight simple faces follow the rim. All smaller joints are texels.
    corners=[(-77,-83),(77,-83),(96,-63),(96,62),(77,82),(-78,82),(-96,62),(-96,-63)]
    rim=[(x+i,y+j) for i,j in corners]
    for i,a in enumerate(rim):
        c=rim[(i+1)%8]
        card('Wing brick',a,c,top-24,24)
    panel('Wing flagstone',[(a,b,top) for a,b in rim],uv=[((i+96)/192,(82-j)/165) for i,j in corners])
    panel('Wing brick',[(a,b,top-24) for a,b in reversed(rim)],uv=[((i+96)/192,(82-j)/165) for i,j in reversed(corners)])
    hull(x,y,top-12,188,158,24)
    # Rough vertical continuation and rebar at the back corners only.
    capx,capy=x+sign*62,y+55
    high=58 if frontier else (101 if sign==1 else 151)
    n=1 if frontier else 2
    for i in range(n):
        solid('Wing brick',capx,capy,top+high*i/n,51,50,high/n,'Wing flagstone')
    hull(capx,capy,top+high/2,51,50,high)
    front('Rods',capx,capy-2,top+high-4,42,65,sign>0)
    front('Lantern',capx,capy-27,top+13,33,33)
    # Projecting joists and a strip of indigo canvas signal the jump edge.
    if frontier:
        front('Dustsheet',x+19,y-86,top-98,105,82,True)
    elif sign==1:
        front('Sun pennant',x+43,y-85,top-92,41,76)
    else:
        front('Coil',capx+28,capy-27,top+1,36,19)
ledge(157,486,1521,1)
ledge(-170,486,1542,-1)
ledge(-170,181,1505,-1,True)
emit('TowerWorks')
(out/'SouthGateGeometry.json').write_text(json.dumps(meta,indent=2)+'\n')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'SouthGate.blend'),compress=True)
