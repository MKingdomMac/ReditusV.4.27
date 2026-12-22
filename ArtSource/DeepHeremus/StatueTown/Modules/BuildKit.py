"""Modular Deep Heremus exteriors. Build from a clean Blender background process."""
import sys, json, math, random
from pathlib import Path
import bpy
from math import radians, sin, cos, pi
from mathutils import Vector as V
here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent))
sys.dont_write_bytecode = True
import Square as sq
from Square import box, beam, drum, poly, hull, front, window, barrel, stairs, awning, start, clutter
sq.output = here
spec = {}
recipes = {}
prefix = 'Kit_'

def emit(name, offset=0, width=6, depth=4.5, height=3):
    """All interchangeable shells share a centre pivot. The front is +Y in UE."""
    scale = (6/width, 4.5/depth, 3/height)
    def point(p):
        return (p[0]*scale[0], p[1]*scale[1], (p[2]-offset)*scale[2])
    sq.verts[:] = [point(p) for p in sq.verts]
    sq.hulls[:] = [(point(p), tuple(a*b for a,b in zip(size,scale))) for p,size in sq.hulls]
    assert name not in spec and sq.verts
    sq.finish(prefix+name)
    spec[name] = sq.data[prefix+name]
    start()

def iron_lantern(x,y,z):
    # Hood, oxidized cap and opaque amber panes, with no emissive contribution.
    beam((x,y,z+.17),(x,y-.36,z+.17),.044,'iron')
    beam((x,y,z-.04),(x,y-.26,z+.16),.043,'iron')
    y -= .315
    drum(x,y,z+.107,.025,.147,'iron',N=6)
    drum(x,y,z,.165,.116,'teal',N=6,r2=.042)
    drum(x,y,z-.186,.105,.252,'brass',N=6,r2=.136)
    drum(x,y,z-.333,.144,.067,'iron',N=6)
    for s in [-1,1]:
        beam((x+s*.087,y-.076,z-.33),(x+s*.111,y-.076,z-.049),.022,'iron')

def landmark(name, z):
    # Reuse the original hand-built details. Give each piece a local snap plane.
    if name in ('Base_Inn','Floor_HalfTimber','Roof_BrokenGable','Trim_Inn','Dress_Inn'):
        if name=='Base_Inn':
            iron_lantern(.371,-2.113,2.34)
        if name=='Floor_HalfTimber':
            box(0,0,z+.031,5.42,4.25,.148,'beam')
            for s in [-1,1]:
                for x in [.528,1.814]:
                    beam((s*x,-2.172,3.226),(s*(x+.43),-2.172,3.08),.058,'oak')
        if name=='Roof_BrokenGable':
            for s in [-1,1]:
                for x in [1.72,2.312]:
                    beam((s*x,-2.198,5.217),(s*(x-.411),-2.198,6.02-.646*(x-1.72)),.099,'oak')
            box(-1.93,.94,7.455,.65,.71,.066,'beam')
        emit(name,z,5.30,4.14,2.385 if name=='Floor_HalfTimber' else 2.778)
    elif name in ('Base_Cafe','Roof_Terrace','Trim_Stripes','Trim_Bistro','Trim_RoseCrest','Dress_Cafe'):
        if name=='Base_Cafe':
            for s in [-1,1]:
                iron_lantern(s*.71,-2.394,2.405)
        if name=='Roof_Terrace':
            box(0,0,z-.015,6.143,4.648,.105,'brick',top='board')
        emit(name,z,6.04,4.58,3.277 if z==0 else 3)
    elif name in ('Base_Garage','Roof_Corrugated','Trim_Wheel','Dress_Garage'):
        sq.hulls.clear()
        if name=='Base_Garage':
            hull(0,0,1.28,5.481,4.724,4.11)
        emit(name,z,5.426,4.722,3.48 if not z else 3)
    elif name.startswith('Clock_'):
        sq.hulls.clear()
        if name=='Clock_Foundation': hull(0,0,1.921,3.30,3.42,5.938)
        if name=='Clock_Dials': hull(0,0,6.589,2.99,2.99,3.398)
        emit(name,z)
    elif name.startswith('Tank_'):
        sq.hulls.clear()
        if name=='Tank_Frame': hull(0,0,1.913,1.859,1.859,5.379)
        emit(name,z)
    elif name.startswith('Market_'):
        sq.hulls.clear()
        if name=='Market_Posts': hull(0,0,.421,3.287,1.796,1.228)
        emit(name,z)
    else:
        emit(name,z)

sq.part=landmark
sq.tavern()
sq.cafe()
sq.tower()
sq.workshop()
sq.arcade()
sq.pump()
sq.market()

def storey(trim, plaster, upper=False):
    start()
    if not upper:
        box(0,0,-1.107,6,4.5,2.61,'stone')
        box(0,0,.429,6.041,4.53,.535,'brick')
        box(0,0,.701,6.088,4.58,.109,'stone')
        hull(0,0,.30,6,4.5,5.4)
    else:
        box(0,0,.042,6.131,4.581,.139,'beam')
        hull(0,0,1.5,6,4.5,3.0)
    # A continuous plaster field behind the posts, with recessed side bays.
    bottom = .681 if not upper else .03
    box(0,0,(bottom+2.863)/2,6,4.5,2.863-bottom,plaster)
    for s in (-1,1):
        for t in (-1,1):
            box(s*2.923,t*2.185,1.5,.275,.248,2.971,trim)
            for z in [.79,2.722]:
                box(s*2.923,t*2.185,z,.313,.289,.126,'stone' if trim=='brick' else 'oak')
            box(s*3.014,t*1.023,1.553,.12,1.136,1.669,'beam',s='win1' if t==1 else 'win2')
            box(s*3.044,t*1.023,.734,.211,1.271,.121,'stone')
            # A back window so a rotated house reads from both alleys.
            box(s*1.417,2.282,1.501,1.196,.102,1.705,'win1')
        box(s*3.004,0,1.489,.135,.137,2.814,trim)
    for w,d,z,h,t in [(6.118,4.616,2.789,.156,'beam'),(6.222,4.726,2.898,.116,trim),(6.313,4.794,2.974,.052,'stone')]:
        box(0,0,z,w,d,h,t)
    for j in range(9):
        box((j-4)*.698,-2.329,2.632,.139,.221,.238,'oak')

def street():
    for name,trim,tx,idx in [('Merchant','brick','ivory',1),('Shutters','beam','plaster',0),('Apothecary','teal','plaster',1)]:
        storey(trim,tx)
        for i,x in enumerate([-1.795,0,1.795]):
            if idx==i:
                front(x,-2.32,1.451,1.203,2.311,'door',.152)
                stairs(x,-2.436,1.391)
                for s in [-1,1]:
                    box(x+s*.653,-2.35,1.478,.098,.184,2.433,'oak')
                iron_lantern(x+.754,-2.353,2.22)
            else:
                window(x,-2.285,1.681,1.115,1.731,2 if name=='Shutters' and i==2 else i%2,True)
                box(x,-2.337,2.56,1.381,.214,.119,trim)
        if name=='Merchant':
            for s in [-1,1]:
                drum(s*2.782,-2.385,1.483,.059,2.945,'copper',N=8)
                for z in [.756,2.464]:drum(s*2.782,-2.385,z,.089,.08,'brass',N=8)
        if name=='Shutters':
            for x in [-.922,.924]:box(x,-2.284,1.491,.129,.121,2.693,'beam')
        emit('Base_'+name)
    for name,trim,tx in [('Gallery','brick','ivory'),('Braced','beam','plaster')]:
        storey(trim,tx,True)
        for j,x in enumerate([-1.82,0,1.82]):
            window(x,-2.292,1.559,1.169,1.673,2 if j==0 and name=='Braced' else j%2,True)
            if name=='Braced':
                for s in [-1,1]:
                    beam((x+s*.794,-2.29,.126),(x+s*.081,-2.29,.625),.113,'oak')
        for x in [-.918,.918]:
            box(x,-2.278,1.47,.14,.161,2.85,trim)
        box(0,-2.314,.664,5.803,.182,.145,trim)
        emit('Floor_'+name)

def balcony():
    start()
    box(0,-2.675,.152,4.571,1.017,.158,'beam',top='board')
    for s in [-1,1]:
        for x in [.654,1.99]:
            beam((s*x,-2.29,-.472),(s*x,-3.074,.103),.148,'oak')
        box(s*2.197,-2.752,1.048,.091,.884,.077,'brass')
        for y in [-2.428,-2.787]:
            box(s*2.193,y,.625,.067,.063,.841,'iron')
    for j in range(17):
        x=(j-8)*.274
        box(x,-3.136,.621,.063,.064,.846,'iron')
        if j%4==0:drum(x,-3.136,1.119,.072,.116,'brass',N=6)
    box(0,-3.136,1.041,4.526,.09,.094,'brass')
    box(0,-3.136,.318,4.513,.063,.066,'iron')
    emit('Trim_Balcony')
    front(0,-3.211,.366,.844,1.391,'rose',.058)
    emit('Trim_Rose')
    awning(0,-2.325,2.769,5.03,'teal')
    front(0,-2.463,3.126,1.025,.799,'briar')
    emit('Trim_Herbalist')
    awning(-1.793,-2.316,2.804,1.974,'tile')
    emit('Trim_TileHood')
    for x in [1.489,2.119]:barrel(x,-2.699,.06)
    box(2.492,-3.174,.263,.554,.476,.541,'crate',ang=(0,0,-14))
    emit('Dress_Barrels')

street()
balcony()
def chimney(x,y,z):
    box(x,y,z+.724,.517,.58,1.893,'brick')
    for h,t in [(1.36,'beam'),(1.595,'stone')]:
        box(x,y,z+h,.644,.647,.105,t,top='coal')
    for dy in [-.142,.142]:
        drum(x,y+dy,z+1.795,.118,.323,'copper','coal',N=8)

def roofs():
    start()
    # A roof with no surviving ridge. A skewed beam and joists break up the silhouette.
    box(0,0,.025,6.06,4.581,.153,'brick',top='coal')
    sq.brokenwall(6,4.5,.062)
    for i in range(5):
        box(sq.rand(-2,2),0,.182,.195,sq.rand(1.675,4.21),.174,'beam',ang=(sq.rand(-14,13),0,sq.rand(-23,19)))
    clutter(0,0,.157,2.29,1.613,32)
    chimney(2.319,1.585,.045)
    emit('Roof_Rubble')
    # A transverse pitched roof. Missing shingles reveal individual battens.
    box(0,0,.027,6.116,4.633,.153,'beam',top='coal')
    for s in (-1,1):
        pts=[(3.01*s,-2.25,.022),(3.01*s,2.25,.022),(3.01*s,0,2.048)]
        poly(pts[::s],'ivory',[(0,1),(1,1),(.5,0)])
        box(3.026*s,0,1,.139,.172,1.98,'beam')
        for t in (-1,1):beam((3.074*s,0,2.056),(3.074*s,t*2.579,-.053),.175,'beam')
    for s in (-1,1):
        for i in range(11):
            x=(i-5)*.634
            beam((x,0,2.05),(x,s*2.581,-.077),.106,'oak')
        for j in range(5):
            a=.264+j*.516
            beam((-3.159,s*a,2.048-a*.817),(3.159,s*a,2.048-a*.817),.064,'oak')
            for i in range(6):
                if (i,j) in ([(4,2),(4,1),(5,2),(3,1),(4,3)] if s<0 else [(0,1),(1,2),(1,3)]):continue
                box((i-2.5)*1.064,s*a,2.157-a*.817,1.079,.708,.105,'beam',top='tile2' if (i+j)%3 else 'tile',ang=(-s*39.25,0,0))
    box(0,0,2.174,6.436,.212,.224,'tile')
    # Small projecting dormer with a shuttered recess.
    x=-1.234
    box(x,-1.606,1.014,1.447,1.288,1.208,'plaster')
    front(x,-2.262,1.056,.826,.947,'win2')
    box(x,-2.328,.562,1.124,.188,.113,'beam')
    poly([(x-.744,-2.262,1.617),(x+.744,-2.262,1.617),(x,-2.262,2.231)],'ivory',[(0,1),(1,1),(.5,0)])
    for s in (-1,1):
        box(x+s*.621,-2.259,1.122,.107,.163,1.171,'beam')
        box(x+s*.457,-1.623,1.895,1.194,1.634,.122,'beam',top='tile2',ang=(0,s*39,0))
        beam((x,-2.477,2.257),(x+s*.946,-2.477,1.496),.114,'beam')
    chimney(2.184,.806,1.151)
    emit('Roof_Dormer')

roofs()

# The Rose Quarter. All floors, including the lintel, fit the same 300 cm snap.
def flower(x,z,y=-2.561):
    box(x,y,z,1.115,.319,.238,'oak',f='frieze',top='coal')
    box(x,y-.012,z-.111,1.19,.343,.052,'beam')
    # Offset blooms give the planter an uneven silhouette.
    for i in range(3):
        a=x+(i-1)*.329
        box(a,y+.013*(i%2),z+.154,.365,.284,.187+.073*(i%2),'roses',ang=(0,7*(i-1),0))
    for s in [-1,1]:
        beam((x+s*.37,y+.215,z-.31),(x+s*.37,y-.113,z-.087),.067,'iron')

def pier(x,y,z,paint):
    box(x,y,z+1.46,.244,.263,2.86,paint)
    for a,b,w,t in [(.21,.42,.39,'sunbleached'),(.486,.129,.351,'oak'),(.58,.062,.274,'brass'),
                     (2.384,.076,.28,'brass'),(2.519,.179,.323,'oak'),(2.655,.1,.415,'sunbleached')]:
        box(x,y,z+a,w,w*.82,b,t)
    box(x,y-.133,z+1.47,.061,.03,1.663,'copper')

def terrace(upper=False,stone=False):
    start()
    if not upper:
        box(0,0,-1.055,5.995,4.495,2.47,'sunbleached')
        box(0,0,.22,6.114,4.599,.247,'stone')
        hull(0,0,.31,6,4.5,5.18)
    else:
        box(0,0,.052,6.141,4.629,.129,'oak')
        hull(0,0,1.5,6,4.5,3)
    tx='sunbleached' if stone else 'beam'
    box(0,0,1.452,6,4.5,2.825,tx)
    for s in [-1,1]:
        for t in [-1,1]:
            box(3.01*s,t*1.037,1.539,.112,1.224,1.824,'beam',s='tracery')
            box(3.033*s,t*1.037,.654,.2,1.374,.149,'stone')
            box(1.436*s,2.274,1.504,1.234,.138,1.835,'beam',f=None)
            box(1.436*s,2.358,1.49,1.112,.047,1.666,'dusk')
        box(s*2.89,2.184,1.481,.326,.241,2.889,'oak')
        box(s*3.006,0,1.488,.145,.231,2.755,'oak')
    for w,d,z,h,tex in [(6.136,4.62,2.719,.174,'oak'),(6.215,4.74,2.848,.1,'beam'),(6.338,4.847,2.953,.094,'stone')]:
        box(0,0,z,w,d,h,tex)
    for x in [-2.814,-.934,.934,2.814]:pier(x,-2.348,0,'oak' if stone else 'beam')
    for i in range(3):
        box((i-1)*1.879,-2.398,2.743,1.876,.104,.155,'oak',f='frieze')

def shop():
    for side in [0,1]:
        terrace(False,side)
        x=-1.871*side
        front(x,-2.273,1.467,1.545,2.342,'portico',.107)
        stairs(x,-2.447,1.58)
        for a in [-1.871,0,1.871]:
            if a==x:continue
            # Projecting display cases with bottles behind a strapped sill.
            box(a,-2.367,.623,1.541,.417,.554,'teal' if side else 'iron')
            box(a,-2.421,1.673,1.469,.379,1.474,'beam',f='dusk',s='dusk')
            box(a,-2.416,.936,1.575,.525,.104,'oak')
            box(a,-2.428,2.461,1.635,.537,.169,'beam',f='frieze')
            for u in [-1,0,1]:
                box(a+u*.678,-2.624,1.691,.055,.062,1.397,'copper')
            box(a,-2.627,1.956,1.4,.064,.048,'oak')
            for i in range(6):
                b=a+(i-2.5)*.222
                c=['green','copper','blue','wine'][i%4]
                drum(b,-2.696,1.115,.07,.238,c,N=6,r2=.082)
                drum(b,-2.696,1.265,.042,.082,c,'brass',N=6)
            box(a,-2.766,1.018,1.459,.055,.073,'brass')
        iron_lantern(x+.923,-2.512,2.23)
        if not side:iron_lantern(-.923,-2.512,2.23)
        emit('Base_Sundries' if side else 'Base_Rosehall')
    for stone in [False,True]:
        terrace(True,stone)
        for i,x in enumerate([-1.871,0,1.871]):
            front(x,-2.304,1.477,1.367,1.919,'tracery',.168)
            box(x,-2.401,.53,1.473,.329,.147,'stone')
            if i!=1:flower(x,.674)
            if stone:
                box(x,-2.358,2.45,1.532,.221,.109,'beam')
                for s in [-1,1]:beam((x+s*.75,-2.47,2.507),(x,-2.47,2.649),.089,'oak')
            elif i==1:
                flower(x,.68)
        emit('Floor_Orchard' if stone else 'Floor_Rosery')
    # Short curved balustrade, a draped crimson pelmet, and a matching pendant.
    box(0,-2.778,.044,2.121,1.085,.178,'beam',f='frieze',top='pave')
    for s in [-1,1]:
        beam((s*.86,-2.458,-.331),(s*.86,-3.171,-.026),.12,'oak')
        box(s*.977,-2.85,.921,.116,.982,.101,'oak')
        for y in [-2.62,-2.93]:box(s*.977,y,.468,.063,.064,.791,'iron')
    for i in range(-4,5):
        x=i*.242
        drum(x,-3.261,.487,.061,.786,'sunbleached',N=6)
        drum(x,-3.261,.565,.106,.241,'stone',N=6,r2=.05)
    box(0,-3.264,.934,2.15,.183,.117,'oak')
    for s in [-1,1]:
        drum(s*.968,-3.26,1.038,.121,.158,'brass',N=8,r2=.074)
    front(0,-3.392,.102,.737,.992,'rose',.041)
    emit('Trim_Loggia')
    for x in [-1.871,0,1.871]:
        for i in range(6):
            def f(t):return V((x+(t-.5)*1.864,-2.632-.081*sin(pi*t),2.871-.223*sin(pi*t)))
            a,b=f(i/6),f((i+1)/6)
            beam(a,b,.174,'cloth')
            beam(a-V((0,.019,.096)),b-V((0,.019,.096)),.032,'brass')
        drum(x-.924,-2.646,2.732,.071,.265,'brass',N=6)
    emit('Trim_Swags')
    awning(0,-2.466,2.691,2.054,'awningGreen')
    for i in range(12):
        x=(i-5.5)*.166
        box(x,-3.263,2.278,.158,.062,.108,'teal' if i%2 else 'lime')
    emit('Trim_Silk')
    # A freestanding covered entrance stair between two buildings, curbed at both edges.
    box(0,.802,.39,3.476,2.884,4.984,'sunbleached',top='pave')
    box(0,.808,2.94,3.567,2.897,.126,'stone',top='pave')
    hull(0,.8,1.44,3.465,2.888,3.096)
    for i in range(18):
        y=-5.893+.3*i
        h=(i+1)/6
        box(0,y,h*.5-.942,3.408,.3,h+1.866,'sunbleached',top='pave')
        box(0,y-.147,h-.031,3.416,.089,.048,'stone')
        if i%2: hull(0,y-.15,h/2-.1,3.407,.6,h+.2)
    for s in [-1,1]:
        x=1.636*s
        for i in [0,6,12,17]:
            h=(i+1)/6
            y=-5.9+i*.3
            box(x,y,h+.186,.292,.318,1.615,'brick')
            box(x,y,h+1.021,.382,.396,.119,'stone')
            drum(x,y,h+1.182,.137,.25,'copper',N=6,r2=.052)
        for a in [.236,.893]:
            beam((x,-5.993,a+.121),(x,-.688,a+3.068),.123,'oak')
        for i in range(17):box(x,-5.742+i*.3,i/6+.734,.057,.06,.712,'iron')
        box(x,.82,3.451,.187,2.879,.883,'brick')
    # A recessed arch at the upper landing, closed with shutters.
    box(0,1.963,4.343,3.392,.44,2.769,'sunbleached')
    front(0,1.687,4.22,1.634,2.418,'portico')
    box(0,1.937,5.733,3.582,.659,.134,'stone')
    hull(0,1.963,4.343,3.392,.44,2.769)
    emit('Steps_RoseWalk')
shop()

def mansard():
    for twin in [False,True]:
        # Hipped slate cap with a low weathered deck. Each face has its own UV island.
        box(0,0,.046,6.314,4.897,.105,'oak')
        for j in range(4):
            def corner(i,q):
                return V(((1 if i%4 in [1,2] else -1)*(3.136-.749*q),(1 if i%4<2 else -1)*(2.433-.814*q),.065+1.863*q))
            n=3 if j%2==0 else 2
            for i in range(n):
                def pt(u,v):return corner(j,v).lerp(corner(j+1,v),u/n)
                poly([pt(i,0),pt(i+1,0),pt(i+1,1),pt(i,1)],'slate')
            beam(corner(j,0),corner(j,1),.142,'stone')
        box(0,0,1.941,4.971,3.425,.153,'beam',top='ash')
        box(0,0,2.038,4.893,3.243,.093,'stone',top='pave')
        for x in ([-1.307,1.307] if twin else [0]):
            box(x,-2.096,.779,1.267,.74,1.351,'beam')
            front(x,-2.498,.837,.971,1.15,'tracery')
            box(x,-2.463,.236,1.383,.273,.138,'oak')
            poly([(x-.636,-2.468,1.451),(x+.636,-2.468,1.451),(x,-2.468,1.956)],'sunbleached',[(0,1),(1,1),(.5,0)])
            for s in [-1,1]:
                beam((x+s*.615,-2.49,.215),(x+s*.615,-2.49,1.412),.114,'oak')
                box(x+s*.367,-2.081,1.697,.958,1.227,.116,'beam',top='slate',ang=(0,s*38.4,0))
                beam((x,-2.701,1.985),(x+s*.779,-2.701,1.363),.108,'stone')
        for s in [-1,1]:
            for h in [2.169,2.504]:box(0,s*1.531,h,4.758,.066,.058,'iron')
            for i in range(-9,10):
                x=i*.258
                if not twin and s<0 and i>3:continue
                box(x,s*1.525,2.339,.044,.041,.584,'iron')
                if i%3==0:drum(x,s*1.525,2.679,.071,.154,'copper',N=6,r2=.012)
            box(2.32*s,0,2.488,.074,3.119,.066,'iron')
            for i in range(-4,5):box(2.32*s,i*.329,2.326,.042,.054,.507,'iron')
        chimney(1.707 if twin else -1.621,.581,1.835)
        if twin:chimney(-1.556,1.059,1.386)
        else:
            beam((.93,-1.532,2.514),(1.811,-1.915,2.028),.067,'iron')
            clutter(.377,-1.028,2.127,.516,.261,6)
        emit('Roof_TwinLights' if twin else 'Roof_Slate')
mansard()


def plan(label,width,depth,height,*pieces):
    # Every attachment has unit relative scale. All measurements here are in cm.
    entries = [[n,z] for n,z in pieces]
    assert all(n in spec for n,z in entries) and entries[0][1]==0
    assert len({(n,z) for n,z in entries})==len(entries)
    recipes[label] = {'scale':[width/6,depth/4.5,height/3],'pieces':entries}

plan('Lantern Tavern',5.3,4.14,2.778,('Base_Inn',0),('Floor_HalfTimber',300),('Roof_BrokenGable',600),('Trim_Inn',0),('Dress_Inn',0))
plan('Rose Cafe',6.04,4.58,3.277,('Base_Cafe',0),('Roof_Terrace',300),('Trim_Stripes',0),('Trim_RoseCrest',300),('Trim_Bistro',300),('Dress_Cafe',0))
plan('Motor Works',5.426,4.722,3.48,('Base_Garage',0),('Roof_Corrugated',300),('Trim_Wheel',300),('Dress_Garage',0))
plan('West Lodgings',4.747,4.301,2.96,('Base_Shutters',0),('Trim_TileHood',0),('Floor_Braced',300),('Roof_Dormer',600))
plan('East Lodgings',4.747,4.301,2.96,('Base_Shutters',0),('Floor_Gallery',300),('Trim_Balcony',300),('Roof_Rubble',600))
plan('Canal House',5.271,4.199,2.85,('Base_Merchant',0),('Floor_Gallery',300),('Floor_Braced',600),('Trim_Balcony',300),('Dress_Barrels',0),('Roof_BrokenGable',900))
plan('Copper Exchange',5.5,4.12,2.96,('Base_Merchant',0),('Floor_Braced',300),('Trim_Balcony',300),('Trim_Rose',300),('Roof_Dormer',600))
plan('Apothecary',4.934,3.441,3.277,('Base_Apothecary',0),('Trim_Herbalist',0),('Roof_Rubble',300))
plan('Clock House',6,4.5,3,('Clock_Foundation',0),('Clock_Dials',489),('Clock_Dome',862.8))
plan('Rose Arcade',6,4.5,3,('Arcade_Columns',0),('Arcade_Arches',250),('Arcade_Roses',250))
plan('Water Tower',6,4.5,3,('Tank_Frame',0),('Tank_Cistern',427.75),('Tank_Ladder',0))
for label in ['Covered Market 1','Covered Market 2','Fruit Stand']:
    plan(label,6,4.5,3,('Market_Posts',0),('Market_Canopy',247),('Market_Fruit',0))
plan('Rose Hall',6,4.5,3,('Base_Rosehall',0),('Floor_Orchard',300),('Trim_Loggia',300),('Floor_Rosery',600),('Trim_Swags',600),('Roof_TwinLights',900))
plan('Draper',5.3,4.5,3,('Base_Merchant',0),('Trim_Silk',0),('Floor_Orchard',300),('Roof_Slate',600))
plan('Vintner',5.7,4.5,3,('Base_Sundries',0),('Dress_Barrels',0),('Floor_Rosery',300),('Roof_Dormer',600))
plan('Glasshouse',5.95,4.5,3,('Base_Sundries',0),('Floor_Braced',300),('Trim_Balcony',300),('Floor_Orchard',600),('Roof_Slate',900))
plan('Goldsmith',5.27,4.5,3,('Base_Rosehall',0),('Trim_Silk',0),('Floor_Rosery',300),('Trim_Swags',300),('Roof_Rubble',600))
plan('Arcadian',5.4,4.5,3,('Base_Apothecary',0),('Floor_Orchard',300),('Trim_Loggia',300),('Roof_TwinLights',600))
plan('Rose Walk',6,4.5,3,('Steps_RoseWalk',0))
sys.path.insert(0, str(here))
import RuinKit
RuinKit.build(emit,recipes,iron_lantern,flower,pier)
assert set(spec)==set(n for d in recipes.values() for n,z in d['pieces'])
(here/'Modules.json').write_text(json.dumps({'meshes':spec,'buildings':recipes},indent=2))
print('TOWN kit ready',len(spec),'meshes',sum(len(d['pieces']) for d in recipes.values()),'placed pieces')

# A linked library and editable examples in the same Blender file.
sc=sq.sc
library=bpy.data.collections.new('Parts by snap plane')
sc.collection.children.link(library)
for i,(name,o) in enumerate(sq.models.items()):
    for target in (o,*o.children):
        library.objects.link(target)
        sc.collection.objects.unlink(target)
    o.location=((i%6)*9,20+(i//6)*9,0)
    o.asset_mark()
    o.asset_data.description='Deep Heremus • '+name.replace('_',' ')
library.hide_render=True
for i,(label,d) in enumerate(recipes.items()):
    coll=bpy.data.collections.new(label)
    sc.collection.children.link(coll)
    parent=bpy.data.objects.new(label,None)
    coll.objects.link(parent)
    parent.location=((i%4)*9,-(i//4)*9,0)
    parent.scale=d['scale']
    for name,z in d['pieces']:
        source=sq.models[prefix+name]
        obj=bpy.data.objects.new(label+' / '+name,source.data)
        coll.objects.link(obj)
        obj.parent=parent
        obj.location=(0,0,z*.01)

sc.world=bpy.data.worlds.new('Desert shade')
sc.world.color=(.56,.49,.49)
bpy.ops.object.light_add(type='SUN')
sun=bpy.context.object
sun.data.energy=3.15
sun.data.angle=.106
sun.rotation_euler=V((.48,.62,-1.08)).to_track_quat('-Z','Y').to_euler()
camera=bpy.data.cameras.new('Kit overview')
c=bpy.data.objects.new('Kit overview',camera)
sc.collection.objects.link(c)
sc.camera=c
camera.type='ORTHO'
sc.render.engine='CYCLES'
sc.cycles.samples=4
sc.cycles.max_bounces=1
sc.cycles.use_denoising=True
sc.render.resolution_x=1650
sc.render.resolution_y=925
sc.render.resolution_percentage=100
sc.view_settings.view_transform='Standard'
bpy.context.preferences.filepaths.save_version=0
for im in bpy.data.images:
    if im.source=='FILE' and im.filepath:im.filepath='//../'+Path(im.filepath).name
def frame(target,span):
    camera.ortho_scale=span
    c.location=V(target)+V((7,-30,16))
    c.rotation_euler=(V(target)-c.location).to_track_quat('-Z','Y').to_euler()
frame((13.5,-31.5,3.75),97)
bpy.ops.wm.save_as_mainfile(filepath=str(here/'StatueSquareKit.blend'),compress=True)
if '--preview' in sys.argv:
    for i,(names,z,span) in enumerate([
        (['Lantern Tavern','Rose Cafe','Copper Exchange'],3.43,23.7),
        (['Draper','Rose Hall','Vintner','Rose Walk'],5.11,26.4),
    ]):
        for label in recipes:
            bpy.data.collections[label].hide_render=label not in names
        for j,label in enumerate(names):
            bpy.data.objects[label].location=((j-1)*7.28,0,0) if i==0 else ([-8.098,-1.99,4.3,9.403][j],0,0)
        if i:
            c.location=V((3,-36,13.6))
            c.rotation_euler=(V((0,0,z))-c.location).to_track_quat('-Z','Y').to_euler()
            camera.ortho_scale=span
        else:frame((0,0,z),span)
        sc.render.filepath=str(here/('Street%d.png'%(i+1)))
        bpy.ops.render.render(write_still=True)
if '--ruin-preview' in sys.argv:
    names=['Lantern Tavern Ruin','Rose Hall Ruin','Vintner Ruin',
           'Goldsmith Ruin','Apothecary Ruin','Rose Cafe Ruin']
    for label in recipes:
        bpy.data.collections[label].hide_render=label not in names
    for j,label in enumerate(names):
        bpy.data.objects[label].location=(((j%3)-1)*6.8,0,4.95 if j<3 else -6.75)
    c.location=V((4.35,-42,13.76))
    c.rotation_euler=(V((0,0,3.875))-c.location).to_track_quat('-Z','Y').to_euler()
    camera.ortho_scale=28.4
    sc.render.resolution_x=1460
    sc.render.resolution_y=1730
    sc.render.filepath=str(here/'Ruins.png')
    bpy.ops.render.render(write_still=True)

