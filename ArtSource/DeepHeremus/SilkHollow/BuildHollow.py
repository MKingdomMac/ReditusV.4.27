"""Build the modular cave of Silk Hollow in Blender 5.2 (background).
Layout coordinates are metres, north up the page, positive X east.
"""
import bpy, sys, json, random, math
from math import pi, sin, cos
from pathlib import Path
from mathutils import Vector as V
here=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(here.parent/'StatueTown'))
sys.path.insert(0,str(here))
from Brood import expand, level, GAPS, PITS, OPEN, SITES, FALLS, SHIFT, solve, distance
import Square as kit
from Square import start,box,beam,hull,poly,front,drum
kit.output=here
rng=random.Random(7995)
rr=rng.uniform
S=2.4
cells=set()
def room(x1,y1,x2,y2):
    cells.update((x,y) for x in range(x1,x2+1) for y in range(y1,y2+1))

# Two paths around the central fissure. Both join before the last chamber.
for r in [(-2,0,2,2),(-1,3,1,4),(-3,5,3,7),(-2,8,2,8),
          (-6,6,-4,7),(-9,6,-6,9),(-10,8,-7,10),(-10,11,-9,12),
          (-11,13,-6,16),(-10,17,-7,17),(-8,18,-7,19),(-7,19,-3,20),
          (4,6,7,6),(6,7,7,9),(5,10,10,12),(6,13,9,13),
          (9,14,10,17),(6,17,8,17),(5,17,6,19),(3,19,6,20),
          (-3,18,3,20),(-1,21,1,22),(-4,23,4,26),(-3,27,3,28),(-5,24,5,25),
          (-1,15,1,17),(-2,14,2,15),(11,10,12,11),(12,9,13,9)]:
    room(*r)
# The dry channel is an overlook, separated from the far side by a chasm.
room(-1,9,1,10)
cells.remove((-11,16))
cells.remove((-6,16))
cells.remove((10,10))
cells.remove((-9,6))
cells.remove((10,17))
cells.remove((5,12))
cells.remove((-3,5))
cells.remove((3,5))
# Three cells across at the tight traversable passes and turning room at the brood sites.
for r in [(-9,5,-3,7),(3,5,8,7),(-10,7,-6,9),(-10,8,-8,13),(-9,17,-7,19),
          (-9,18,-3,20),(6,7,8,10),(8,10,10,14),(8,14,10,17),(5,16,9,18),
          (3,18,7,20),(5,10,10,13),(11,9,13,11)]:
    room(*r)
expand(cells,room)
dirs=[(-1,0),(1,0),(0,-1),(0,1)]
walls={(x+a,y+b) for x,y in cells for a in (-1,0,1) for b in (-1,0,1)}-cells-OPEN
void={(x,y) for x,y in walls if -5<=x<=4 and 9<=y<=16}

# Modular, 100 cm authoring units. A 240 cm tile rises 72 cm.
# Centre heights stay inside the entrance's existing save-load probe [-80,+100] cm.
surfaces=['Earth','Silt','Scree','Loam']
slopes={'Floor':(0,0),'UpEast':(1,0),'UpWest':(-1,0),'UpNorth':(0,1),'UpSouth':(0,-1)}
def grade(i,j):
    # Base level (in 72 cm steps) and direction towards the high edge.
    if j>20:return level(i,j)
    if j<=3:return 0,'Floor'
    if j==4:return -1,'UpSouth'
    if j<=10:
        if i==4:return -1,'UpEast'
        if i==5 and j<=7:return 0,'UpEast'
        if i==-4:return -1,'UpWest'
        if i==-5:return 0,'UpWest'
        return (1 if (i<=-6 or i>=5) else -1),'Floor'
    if i<=-6:
        if j==11:return 0,'UpSouth'
        if j==12:return -1,'UpSouth'
        if j<=16:return -1,'Floor'
        if j==17:return -1,'UpNorth'
        return 0,'Floor'
    if i>=5:
        if j==15:return 0,'UpSouth'
        return (1 if j<15 else 0),'Floor'
    if j==21:return 0,'UpNorth'
    if j==22:return 0,'UpSouth'
    return 0,'Floor'
def height(i,j):
    x,y=math.floor(i+.5),math.floor(j+.5)
    k,shape=grade(x,y)
    a,b=slopes[shape]
    return .72*(k+(.5+a*(i-x)+b*(j-y) if a or b else 0))
def emit(pts,uv):
    kit.faces.append(tuple(range(len(kit.verts),len(kit.verts)+len(pts))))
    kit.verts.extend([tuple(p) for p in pts])
    kit.uv.extend(uv)
def floor_piece(name,dx,dy):
    start()
    tag='Silk_'+name
    p=[(-.5,-.5),(.5,-.5),(.5,.5),(-.5,.5)]
    top=[(x,y,.5+(.3*(.5+dx*x+dy*y) if dx or dy else 0)) for x,y in p]
    low=[(x,y,-.5) for x,y in p]
    uv=[(x+.5,y+.5) for x,y in p]
    emit(top,uv)
    emit(low[::-1],uv)
    for i in range(4):
        j=(i+1)%4
        emit([low[i],low[j],top[j],top[i]],uv)
    kit.finish(tag)
    # Keep the single convex hull on the exact 240 cm boundary.
    o=kit.models[tag]
    c=o.copy()
    c.data=o.data.copy()
    c.name='UCX_'+o.name+'_00'
    kit.sc.collection.objects.link(c)
    c.select_set(True)
    # Half-precision HISM instance transforms can open subpixel gaps at 2.4x.
    # Extend the render surface only by 1.8 mm at each edge. Keep tangent UVs continuous.
    for v in o.data.vertices:
        v.co.x*=1.0015
        v.co.y*=1.0015
    for entry in o.data.uv_layers.active.data:
        entry.uv=(entry.uv-V((.5,.5)))*1.0015+V((.5,.5))
    o.data.update()
    kit.data[tag][2]=[round(q,5) for q in o.dimensions]
    bpy.ops.export_scene.fbx(filepath=str(here/(o.name+'.fbx')),use_selection=True,object_types={'MESH'},
        axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False)
    kit.data[tag][1]=1
    c.hide_set(True)
for name,(dx,dy) in slopes.items():floor_piece(name,dx,dy)
floor=[]
for i,j in sorted(cells):
    k,shape=grade(i,j)
    rim=sum((i+a,j+b) not in cells for a,b in dirs)
    choices=[2,2,3,3,0] if rim else [0,0,1,1,1,3]
    recent=[t for x,y,_,_,t,_ in floor if (x==i-1 and j==y) or (x==i and j==y+1)]
    tex=rng.choice([n for n in choices if n not in recent])
    floor.append([i,j,k,shape,tex,round(100*height(i,j))])

# Broken rock shoulders, talus fans and mineral spires. UV scale is constant on each face.
def rockface(points):
    a,b,c=map(V,points)
    n=(b-a).cross(c-a)
    if n.length<1e-7:return
    axis=max(range(3),key=lambda i:abs(n[i]))
    uv=[((p[1] if axis==0 else p[0])*.24,(p[1] if axis==2 else p[2])*.24) for p in points]
    emit([((x/S),(y/S),z/S-.5) for x,y,z in points],uv)
def crag(x,y,base,rx,ry,h,tip=False,n=7):
    yaw=rr(0,2*pi)
    angles=[yaw+2*pi*(j+rr(-.15,.15))/n for j in range(n)]
    rad=[rr(.83,1.16) for _ in angles]
    sx,sy=rr(-.28,.28)*rx,rr(-.24,.24)*ry
    rings=[]
    for f,r in ([(0,1),(.32,.74),(.86,.16),(1,.04)] if tip else [(0,.96),(.44,1.06),(.84,.84),(1,.57)]):
        ring=[]
        for a,v in zip(angles,rad):
            w=v*r*rr(.87,1.13)
            ring.append((x+rx*w*cos(a)+sx*f,y+ry*w*sin(a)+sy*f,base+h*(f+rr(-.076,.076))))
        rings.append(ring)
    if h<0:
        for ring in rings:ring.reverse()
    for i in range(n):
        j=(i+1)%n
        for p,q in zip(rings,rings[1:]):
            rockface([p[i],p[j],q[j]])
            rockface([p[i],q[j],q[i]])
        rockface([rings[-1][i],rings[-1][j],(x+sx,y+sy,base+h*1.053)])
# Each module has a single rectangular perimeter blocker to keep the capsule clear of rough faces.
rocks={'Walls':4.9,'Crag':3.76,'Spire':4.33,'Shelf':2.38,'Outcrop':1.65,'Lip':.52,'Drop':.28}
for tag,h in rocks.items():
    start()
    hull(0,0,-.14,1.,1.,1.86)
    base=-1.87 if tag!='Drop' else -5.56
    # The recessed plug prevents pinholes between the irregular silhouettes.
    def core(pts,t,uvs=None):
        rockface([pts[0],pts[1],pts[2]])
        rockface([pts[0],pts[2],pts[3]])
    kit.poly=core
    box(0,0,(base+h*.53)*.5,2.402,2.402,h*.53-base)
    kit.poly=poly
    # Flaking, broad beds jut further out at the bottom and break into short spurs.
    crag(0,0,base,1.37,1.37,h*.86-base,n=9)
    tiers=max(1,round(h/.76))
    for k in range(tiers):
        z=h*k/tiers
        r=1.56-.24*(k/tiers)
        crag(rr(-.115,.115),rr(-.14,.14),z-.23,r,r*rr(.91,1.07),h/tiers+.21,n=10)
        for j in range(3):
            a=j*2*pi/3+k*.76
            crag(.93*cos(a),.93*sin(a),z-.19,rr(.61,.86),rr(.52,.77),rr(.42,.72)*min(h,1.15),n=7)
    for i in range(9):
        a=i*2*pi/9
        r=rr(.23,.58)
        crag(1.13*cos(a),1.13*sin(a),-.25,r,r*rr(.73,1.27),min(h*.76,r*1.3)+.22,n=5)
    for i in range(15):
        a=rr(0,2*pi)
        r=rr(.058,.245)
        crag(1.48*cos(a),1.48*sin(a),-r*.36,r,r*.78,r*1.2,n=5)
    for i in range(7):
        a=rr(0,pi*2)
        r=rr(.068,.22)
        crag(1.36*cos(a),1.36*sin(a),-.13,r,r,r*rr(2.9,5.7),True,5)
    if h>1.7:
        for i in range(6):
            x,y=rr(-1.1,1.1),rr(-1.1,1.1)
            r=rr(.18,.54)
            crag(x,y,h*.5,r,r,h*rr(.51,.76),True,5)
    if h>3.7:
        # Hanging stone teeth under projecting ledges. Reverse winding when tapering down.
        for n in range(5):
            a=rr(0,pi*2)
            r=rr(.072,.253)
            crag(1.36*cos(a),1.36*sin(a),h*.81,r,r,rr(-1.5,-.62),True,5)
    kit.finish('Silk_'+tag)
edges=[]
for i,j in sorted(walls):
    near=[height(i+a,j+b) for a,b in dirs if (i+a,j+b) in cells]
    base=round(100*min(near or [0]))
    if (i,j) in void:tag='Drop'
    elif (i,j+1) in cells:tag='Lip'
    elif (i,j-1) in cells:tag=rng.choice(['Walls','Spire','Crag'])
    else:tag=rng.choice(['Shelf','Outcrop','Shelf','Crag'])
    if j==29+SHIFT:tag='Walls'
    # This foreground stone sits directly in the camera's view of the eastward jump.
    if (i,j)==(0,33):tag='Lip'
    edges.append([i,j,base,tag,rng.randrange(4)])
# Shadow shell, shaft rims and sandfall rocks only. The silk is now Paper2D.
start()
# Keep the scenery seed stable after retiring twelve wheels and sixteen stays.
for _ in range(12*14*2 + 16*4):
    rng.random()
# Weathered shale lips and bright mineral chips along the cut edges. Keep the
# collision opening exactly one tile wide so the long jump has a clear landing.
for x,y in sorted(OPEN):
    for dx,dy in dirs:
        if (x+dx,y+dy) not in cells:continue
        z=height(x+dx,y+dy)
        for k in range(10):
            d=(k-4.5)*.24
            xx=x*S+dx*1.24+d*dy
            yy=y*S+dy*1.24+d*dx
            box(xx,yy,z-1.35,.28,.28,2.66,'coal')
            box(xx,yy,z-.14,.26,.26,.29,'ash' if k%4 else 'slate')
            if k%4!=2:box(xx+dx*.09,yy+dy*.09,z+.019,.14,.12,.036,('lime' if (x,y) in GAPS else 'copper'))
# Feed each particle ribbon out of a small hanging stone cleft.
for x,y in FALLS:
    z=height(x,y)
    for i in range(6):
        box(S*x+(i-2.5)*.18,S*y+.51,z+3.24+abs(i-2.5)*.07,.216,1.53,rr(.61,.79),'slate' if i%2 else 'ash')
    for i in range(6):
        box(S*x+rr(-.39,.4),S*y+rr(-.16,.28),z+.021,rr(.08,.31),rr(.06,.19),rr(.041,.085),'lime' if i%3 else 'ash')
box(0,94,-6.59,86,220,.3,'coal')
# Close the open sky beyond the cutaway. The ceiling is above the exploration camera.
box(0,94,14.89,89,222,1.6,'coal')
for x in [-40,40]:
    box(x,94,4,3,220,28,'coal')
for y in [-9,197]:
    box(0,y,4,86,4,28,'coal')

kit.finish('Silk_Weir')


# UE transforms are in cm. The FBX convention puts the northern exit on -Y.
spawns=[]
def place(name,i,j,h,size,yaw=0,group='Nest'):
    if group in ('Eggs','Matriarch study','Lantern caps') and j>21.5:j+=SHIFT
    spawns.append([name,round(i*S*100,2),round(-j*S*100,2),h+round(height(i,j)*100,2),size,yaw,group])
for i,j in [(-9.98,7.32),(-6.08,9.29),(-10.96,13.52),(-10.38,16.08),(-6.1,14.38),
            (6.33,13.15),(12.89,9.28),(-4.44,24.38),(-3.01,26.9),(-2.29,27.65),(2.69,27.74),
            (4.71,24.39),(3.94,26.04),(-2.34,19.92)]:
    place('undergroundhole_eggs_1',i,j,-4,rr(.399,.599),rr(-178,178),'Eggs')
for x,y in [(-8.53,14.8),(8.414,11.58),(-7.69,7.26)]:
    place('F_SpiderWalkSouth',x,y,65,1.09,0,'Spider studies')
place('F_SpiderIdle',0,25.77,146,3.54,0,'Matriarch study')
place('RediitManInWeb_Sprite_0',13.05,9.017,51,1.19,0,'Rescue study')
place('RediitManInWeb_Sprite_0',-8.23,16.451,52,1.236,0,'Rescue study')

caps=('SilkLantern','SilkBells','SilkHoney')
for index,(i,j) in enumerate([(-1.796,1.88),(1.99,.81),(-1.096,3.06),(1.14,4.89),(-3,6.98),(3.23,7.08),
            (-7.23,9.18),(-9.91,11.15),(-7.034,15.98),(-8.98,18.95),(-4.49,20.12),
            (6.07,8.08),(7.16,12.94),(10.91,10.84),(9.99,16.47),(5.08,18.18),(1.19,21.02),
            (-3.35,23.15),(3.07,23.07),(-2.93,27.87),(3.46,26.1),(-.97,10.02)]):
    assert (round(i),round(j+SHIFT if j>21.5 else j)) in cells
    # Keep the old size sequence. The second draw selects the species, never the rotation.
    size=rr(.69,1.26)
    species=(index+int(rr(0,3)))%3
    place(caps[species],i,j,0,size,0,'Lantern caps')
lamps=[(0,1,'sky'),(0,5.7,'pool'),(-6,7,'sky'),(-9,9,'pool'),(-9,12,'honey'),
       (-8,15,'pool'),(-7,19,'sky'),(-4,20,'honey'),(5,6,'pool'),(6,9,'sky'),
       (8,11,'pool'),(12,10,'honey'),(9,16,'sky'),(6,18,'pool'),
       (0,19,'sky'),(0,15,'pool'),(0,22,'honey'),(-3.5,25,'pool'),(3.54,25,'pool'),
       (0,25.92,'queen'),(0,9,'sky')]
lamps=[(x,y+(SHIFT if y>=22 else 0),c) for x,y,c in lamps]
# Warm light catches the pale stones on the jump side of each fork.
for n,(x,y) in enumerate([(-1,22),(-4,24),(-7,26),(-7,29.6),(-7,31),(-7,34),(-2,35),(.25,35.1),(2,35),(7,35),(7,39),(7,43),(9,47),(5,47),(1,47),(-4,47),(-5,51),(-5,52.8),(-5,55),(-6,58),(-1,59),(3,59),(7,59),(8,63),(0,63),(0,67),(7,67),(3,69)]):
    lamps.append((x,y,['pool','sky','honey','sky'][n%4]))
for x,y,c in [(10.5,35,'honey'),(13,32,'sky'),(12.6,27.5,'pool'),
              (11,59,'pool'),(13,56,'sky'),(12,52,'honey'),
              (-10,47,'honey'),(-13,49,'pool'),(-13,53,'sky'),(-12,57,'honey')]:
    lamps.append((x,y,c))
for x,y in FALLS:lamps.append((x,y,'sand'))
for n,(x,y) in enumerate([(-2.8,22.14),(-7.62,24.5),(-6.09,27.87),(-10.94,29.16),(-8.18,30.87),
        (-4.23,33.5),(-2.07,36.1),(1.1,31.09),(4.13,34.18),(8.81,36.12),(6.02,39.27),
        (7.9,42.18),(9.98,46.49),(5.59,48.86),(.03,46.01),(-6.63,46),(-4.05,51.08),(-1.16,52.5),
        (-5.87,54.02),(-8.58,57.48),(-3.4,59.98),(.88,58.81),(6.64,58.37),(8.88,61.48),
        (-1.01,63.67),(10.35,63.22),(6.66,67.4),(-1.61,68.95),(3.82,70.1)]):
    assert (round(x),round(y)) in cells,(x,y)
    place(caps[n%3],x,y,0,rr(.78,1.22),0,'Fissure caps')
for x,y in [(-9.8,32.33),(-4.3,36.66),(8.98,33.4),(9.64,48.12),(-6.2,48.92),(-8.2,59.7),(10.5,63),(7.41,69.82)]:
    place('undergroundhole_eggs_1',x,y,-4,rr(.42,.63),rr(-180,180),'Brood')
# Keep both landings, both return corners and the interior of the loop open.
for n,(x,y) in enumerate([(10,36),(14,34),(12,30),(11,28.9),(14,27.3),
         (10.1,58),(14,59.9),(14,55.95),(10,53),(13.85,51.35),
         (-8.55,46),(-12.1,48),(-14,50),(-12.02,53.8),(-13.88,56),(-10,57.97)]):
    assert (round(x),round(y)) in cells
    place(caps[(n+1)%3],x,y,0,rr(.75,1.06),0,'Side passage caps')
for s in (-1,1):print('ROUTE',s,distance(solve(cells,s)),distance(solve(cells,s,False)))
metadata={'holes':sorted(PITS),'gaps':sorted(GAPS),'sites':SITES,'falls':[(x,y,height(x,y)*100) for x,y in FALLS],'meshes':kit.data,'walk':sorted(cells),'pitch':S*100,'props':spawns,'lamps':lamps,
    'floor':floor,'edges':edges,'surfaces':surfaces,'slopes':slopes}
(here/'Layout.json').write_text(json.dumps(metadata,indent=1))
print('HOLLOW',kit.data,len(cells),'walkable cells')
