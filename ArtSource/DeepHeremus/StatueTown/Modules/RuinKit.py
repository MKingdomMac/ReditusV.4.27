"""Breach, window and roof variants for Statue Square, built by BuildKit.py.

Same snap planes, pivots and UCX envelope as the corresponding intact part.
The rooms are scenery, with enough interior depth for oblique street views.
"""
from math import pi, cos, sin
import random
import Square as sq
from Square import box, beam, drum, poly, hull, front, barrel, stairs, start

def wall(a,b,bottom,top,tx='brick',y=-2.103,d=.294):
    box((a+b)/2,y,(bottom+top)/2,b-a,d,top-bottom,tx)

def fracture(a,b,lo,hi,widths,side=1,paint='plaster'):
    """Bonded, stepped returns. Exposed ends alternate headers and broken bricks."""
    course=(hi-lo)/len(widths)
    for i,w in enumerate(widths):
        z=lo+(i+.5)*course
        end=a+w if side>0 else b-w
        x=a if side>0 else b
        depth=.296+.009*(i%3)
        box((x+end)/2,-2.1,z,w,depth,course,paint if i%4!=1 else 'brick')
        box(end+.069*side,-2.099,z,.139,.317,course*.94,
            'brick' if i%3 else 'stone',ang=(0,side*(i%3-1)*5,0))

def shards(x,y,z,w,h,seed):
    # Opaque slivers rooted in three edges of the frame. The centre is empty.
    rng=random.Random(seed)
    for i,(side,edge) in enumerate([(-1,-1),(1,1),(1,-1),(-1,1)]):
        if i==3 and seed%3: continue
        a=x+side*w*.5
        b=z+edge*h*.5
        span=rng.uniform(.342,.491)*w
        drop=rng.uniform(.332,.48)*h
        pieces=[(0,0),(span,0),(.47*span,.29*drop),(.57*span,.55*drop),
                (.273*span,.437*drop),(.303*span,.786*drop),(0,drop)]
        pts=[(a-side*u,y,b-edge*v) for u,v in pieces]
        if edge*side<0:
            pts=[pts[0]]+list(reversed(pts[1:]))
        back=[(u,v+.027,t) for u,v,t in pts]
        for j in range(1,len(pts)-1):
            p,q=pts[j:j+2]
            poly([pts[0],p,q],'windscreen')
            poly([back[0],back[j+1],back[j]],'glass')
            poly([p,back[j],back[j+1],q],'steel')
            if j in (1,3,4,5):
                beam(p,q,.024,'lime' if j!=3 else 'steel',.028)

def casement(x,lo,top,w,seed,arched=True,wood='teal'):
    y=-2.297
    r=w/2
    rise=.33 if arched else 0.
    head=top-rise
    for s in [-1,1]:
        box(x+s*r,y,(lo+head)/2,.111,.165,head-lo+.082,wood)
    box(x,y-.017,lo,w+.26,.315,.117,'stone')
    if arched:
        for i in range(8):
            def edge(j,outer):
                a=pi*j/8
                return (x+(r+outer)*cos(a),y,head+(rise+outer)*sin(a))
            beam(edge(i,0),edge(i+1,0),.109,wood,.184)
            beam(edge(i,.104),edge(i+1,.104),.108,'stone',.153)
        box(x,y-.068,top+.076,.166,.244,.237,'stone')
    else:
        box(x,y,top,w+.122,.216,.129,'oak')
    shards(x,y+.025,(lo+head)/2,w,head-lo,seed)
    box(x,y-.027,head-.043,w,.078,.061,'copper')
    # Snapped muntins with a gap, never a flat painted black pane.
    if seed%2:
        box(x+.038,y,lo+.189,.064,.082,.399,wood)
        box(x,y,top-.28,.06,.099,.56,'oak')
    else:
        beam((x-r,y,head-.41),(x+.148,y-.075,head-.48),.067,'oak')
    if arched:
        for s in [-1,1]:
            beam((x,y,head),(x+s*r*.66,y,head+rise*.74),.043,'brass')

def room(ground=None,ruined=False,inn=False):
    if ground:
        center,depth={'shop':(.31,5.18),'herbs':(.30,5.4),
                      'cafe':(.819*3/3.277,4.257*3/3.277)}[ground]
        hull(0,0,center,6,4.5,depth)
        bottom={'shop':-2.29,'herbs':-2.4,'cafe':-1.399}[ground]
        box(0,0,(bottom+.21)/2,6,4.5,.21-bottom,'sunbleached')
        box(0,0,.245,6.109,4.59,.149,'stone',top='board')
    else:
        if inn:
            hull(0,0,(4-2.778)*3/2.385,6,4.5,2.42*3/2.385)
        else:
            hull(0,0,1.5,6,4.5,3)
        box(0,0,.052,6.14,4.623,.129,'beam',top='board')
    base=.302 if ground else .115
    # Interior panelling, posts and a return wall behind the blown-out bay.
    box(0,2.098,(base+2.976)/2,6,.304,2.976-base,'brick',f='beam')
    for x in [-2.5,-.82,.88,2.5]:
        box(x,1.917,1.55,.172,.194,2.844,'oak')
    box(-2.855,-.137,(base+2.982)/2,.29,4.208,2.982-base,'brick',s='plaster')
    box(-3.012,.033,1.569,.09,1.351,1.852,'beam',s='tracery')
    for y in [-1.994,1.89]:
        box(-3.008,y,1.503,.167,.228,2.96,'beam')
    if ruined:
        for i,h in enumerate([.26,.53,.34,.74,1.12,1.53,1.16,1.99,2.32,2.9]):
            box(2.85,-2.04+i*.42,base+h/2,.3+.009*(i%2),.42,h,'brick')
        beam((2.82,-2.12,base+.2),(2.8,1.92,2.87),.196,'beam')
    else:
        box(2.85,-.14,1.537,.3,4.209,2.867,'brick',s='plaster')
        for y in [-1.232,1.08]:
            box(3.016,y,1.528,.094,1.23,1.765,'beam',s='win1')
        box(0,0,2.816,6.118,4.606,.192,'oak')
        box(0,0,2.952,6.307,4.817,.096,'stone')
        for x in [-2.41,-1.214,.121,1.314,2.513]:
            box(x,-.11,2.66,.144,4.23,.172,'beam')
    box(-.95,.331,1.449,.184,3.314,2.58,'beam')
    beam((-2.7,1.85,.32),(-1.04,1.85,2.68),.123,'oak')

def spill(x,y,base,spread,count,seed):
    rng=random.Random(seed)
    for i in range(count):
        w=rng.uniform(.146,.47)
        h=w*rng.uniform(.45,.8)
        box(x+rng.uniform(-spread,spread),y+rng.uniform(-.456,.477),base+h*.266,
            w,rng.uniform(.18,.347),h,rng.choice(['brick','brick','stone','oak','plaster']),
            ang=(rng.uniform(-20,20),rng.uniform(-29,29),rng.uniform(-65,65)))

def shelves(x,y,z,seed):
    rng=random.Random(seed)
    for s in [-1,1]:
        box(x+s*.699,y,z+.828,.107,.327,1.684,'beam')
    for i in range(3):
        h=z+i*.493+.26
        box(x,y,h,1.48,.387,.081,'oak')
        for j in range(5):
            if rng.random()<.4: continue
            a=x+(j-2)*.222
            col=rng.choice(['teal','blue','wine','green','copper'])
            drum(a,y,h+.165,.077,.249,col,N=6,r2=.082)
            drum(a,y,h+.325,.034,.102,col,'brass',N=6)

def breached(inn,flower):
    room(inn=inn)
    # A single surviving window. A toothed vertical crack removes the next two bays.
    wall(-3,-.95,.117,.551,'stone')
    wall(-3,-2.595,.55,2.758,'brick')
    wall(-1.145,-.924,.551,2.76,'brick')
    wall(-2.595,-1.145,2.29,2.743,'plaster')
    casement(-1.87,.59,2.28,1.38,9 if inn else 6,False if inn else True)
    fracture(-.925,2,.116,2.725,[1.52,.93,.48,.28,.06,.18,.09,.34,.5,1.07])
    fracture(0,3,.116,2.724,[1.01,.69,.46,.27,.11,.14,.28,.18,.33,.48],-1)
    box(-2.803,-2.3,1.42,.19,.216,2.696,'beam')
    box(-1.052,-2.303,1.427,.16,.203,2.679,'oak')
    # Split roof header, with one timber still attached by its tenon.
    box(0,-2.279,2.705,6.06,.262,.16,'beam')
    beam((2.828,-2.22,2.72),(.628,-2.46,.13),.183,'oak')
    if inn:
        beam((.862,-2.255,2.706),(.207,-2.437,1.37),.157,'oak')
        beam((.497,-2.35,1.94),(-.527,-2.038,1.786),.085,'teal')
        beam((1.862,-2.199,2.622),(2.257,-2.246,1.931),.086,'oak')
    else:
        beam((.48,-2.36,2.71),(.787,-2.578,1.864),.131,'oak')
        beam((.764,-2.578,1.865),(1.73,-2.311,2.749),.076,'beam')
    box(1.229,-2.057,.298,2.302,.362,.202,'brick',ang=(3,-7,6))
    box(1.84,-1.614,.447,1.55,.337,.196,'stone',ang=(-8,-15,-17))
    beam((-.52,-1.76,.244),(2.7,-1.898,.871),.158,'teal')
    spill(1.012,-2.03,.155,1.612,22,51)
    if inn:
        box(-2.311,-2.432,1.478,.5,.111,1.81,'teal',f='win2',ang=(-5,9,6))
        box(-1.818,-2.449,1.247,1.409,.13,.137,'oak',ang=(0,23,0))
        barrel(1.975,-1.13,.106,.413)
        barrel(-.294,-.626,.108,.304)
        box(.288,.87,1.372,2.267,.213,.121,'oak')
        for i in range(5):
            box(i*.45-.615,.87,.784,.086,.082,1.193,'teal')
    else:
        flower(-1.87,.652,-2.47)
        shelves(.201,-.923,.112,4)
        box(-.081,-1.827,.377,.865,.473,.516,'oak',f='crate',ang=(3,-7,13))

def lancets(flower,pier):
    room()
    wall(-3,3,.115,.545,'sunbleached')
    for i,x in enumerate([-1.871,0,1.871]):
        wall(x-.738,x+.738,2.416,2.732,'brick')
        casement(x,.571,2.348,1.399,10+i,True,'oak')
        box(x,-2.341,2.743,1.838,.122,.156,'beam',f='frieze')
        if i==2:
            flower(x,.651,-2.492)
        if i==1:
            # The old curtain behind the broken centre window.
            front(x+.474,-1.954,1.755,.47,1.927,'briar')
    for x in [-2.809,-.934,.934,2.809]:
        wall(x-.203,x+.203,.543,2.719,'brick')
        pier(x,-2.285,0,'beam')
    beam((-2.729,-2.475,1.814),(-1.04,-2.475,.839),.146,'oak')
    beam((-2.681,-2.455,1.002),(-1.017,-2.455,.74),.134,'teal')
    spill(.048,-2.21,.6,.475,6,88)

def collapsed(herbs):
    room('herbs' if herbs else None,True)
    base=.319 if herbs else .118
    # The roof fragment lands on the west return. The east wall is gone.
    wall(-3,-2.57,base,2.992,'plaster')
    wall(-1.151,-.754,base,2.994,'brick')
    wall(-2.57,-1.151,2.44,2.994,'plaster')
    for x in (-2.814,-.921):
        box(x,-2.273,1.584,.163,.239,2.851,'oak')
    if herbs:
        front(-1.866,-2.18,1.41,1.478,2.291,'portico',.169)
        stairs(-1.867,-2.454,1.469)
        shelves(.038,-1.161,base,44)
        box(.865,-1.762,.547,1.728,.465,.516,'oak',f='frieze',ang=(0,-6,14))
        box(.94,-1.806,.818,1.977,.573,.117,'teal',ang=(0,-6,14))
        box(1.927,-1.007,.756,1.044,.243,.937,'teal',f='win2',ang=(-34,9,-18))
    else:
        wall(-2.57,-1.151,base,.55,'stone')
        casement(-1.857,.59,2.448,1.399,13)
        box(-1.483,-2.452,1.11,.681,.112,1.496,'beam',f='win2',ang=(-14,-18,5))
        barrel(.326,-.225,.109,.309)
    fracture(-.755,2.998,base,2.984,[2.576,1.426,1.166,.629,.812,.373,.446,.207,.086,.249,.189])
    beam((-.721,-2.243,2.705),(1.607,-1.061,base+.221),.206,'beam')
    beam((1.771,-2.025,base+.167),(2.643,1.854,2.385),.181,'oak')
    beam((.701,-1.983,base+.333),(2.408,-1.282,base+.621),.214,'oak')
    box(1.81,-1.379,base+.359,1.346,1.062,.176,'beam',top='slate',ang=(18,-19,17))
    box(2.392,-1.13,base+.371,.437,.409,.819,'brick',ang=(15,21,10))
    spill(1.049,-2.08,base,1.669,27,18 if herbs else 25)
    spill(1.871,-1.071,base,.87,17,34)
    if herbs:
        spill(1.324,-2.833,-.032,1.313,18,28)

def rafters():
    # Outer purlins and an incomplete lattice, with broken runs of slate.
    box(-2.937,0,.04,.231,4.659,.199,'beam')
    box(-1.733,-2.23,.031,2.731,.279,.195,'oak')
    box(-.082,2.08,.037,6.082,.32,.231,'oak')
    for i,w in enumerate([2.682,2.054,2.9,3.354,4.157,3.727,5.243]):
        y=-2.03+i*.65
        box(-3.11+w/2,y,.074,w,.173,.214,'beam')
        if i in [0,3,6]:
            box(-3.116,y,.076,.056,.186,.226,'oak')
    for i,d in enumerate([4.82,4.376,4.72,3.482,2.09,2.662,1.643,.873]):
        box(-2.927+i*.442,2.32-d/2,.208,.434,d,.133,'oak',top='slate')
    box(-2.859,.039,.329,.275,4.873,.352,'brick',top='stone')
    box(-1.351,2.137,.303,3.226,.282,.231,'stone')
    box(-1.491,-2.246,.292,2.613,.279,.241,'stone')
    box(-2.048,1.359,.747,.626,.713,1.084,'brick')
    box(-2.146,1.332,1.356,.474,.722,.184,'brick')
    box(-2.223,1.145,1.513,.279,.337,.171,'stone',ang=(0,6,0))
    beam((2.612,2.119,.083),(2.531,-.691,-1.436),.157,'oak')
    beam((-.456,-2.249,.039),(.52,-2.218,-.366),.152,'beam')
    spill(-1.971,-1.066,.266,.797,14,71)

def awning_remnant():
    for i in range(7):
        x=-2.868+i*.343
        sag=[0,0,2,4,5,17,28][i]
        z=2.631-sag*.006
        box(x,-2.689,z,.344,1.11,.071,'teal' if i%2==0 else 'lime',ang=(17+sag,0,0))
        box(x,-3.219+sag*.0063,2.379-sag*.015,.337,.067,.19,'cloth' if i%2==0 else 'lime')
    for x in [-2.834,-.938]:
        beam((x,-2.303,1.952),(x,-3.149,2.456),.061,'iron')
    box(-1.824,-2.308,2.812,2.478,.234,.152,'beam',f='frieze')
    beam((-.913,-2.31,2.79),(-.241,-2.795,2.674),.068,'oak')
    front(-.261,-2.779,2.089,.731,1.156,'briar')

def storefront(cafe,iron_lantern):
    room('cafe' if cafe else 'shop')
    cx=0 if cafe else -1.872
    wall(cx-.778,cx+.778,.315,2.746,'beam')
    front(cx,-2.311,1.451,1.448,2.34,'door' if cafe else 'portico',.156)
    stairs(cx,-2.452,1.497)
    for i,x in enumerate([-.795,.795,-2.864,2.864] if cafe else [-2.846,-.95,.954,2.839]):
        box(x,-2.24,1.497,.201,.35,2.55,'beam')
        box(x,-2.252,.509,.287,.396,.46,'stone')
        box(x,-2.264,2.487,.284,.361,.245,'oak')
        if i in [0,1] and (cafe or i==1): iron_lantern(x,-2.419,2.299)
    for i,x in enumerate([-1.836,1.836] if cafe else [0,1.884]):
        w=1.881 if cafe else 1.688
        wall(x-w/2,x+w/2,.304,.823,'teal' if cafe else 'oak',-2.117,.437)
        wall(x-w/2,x+w/2,2.41,2.731,'brick')
        box(x,-2.252,2.523,w+.079,.303,.142,'oak',f='frieze')
        casement(x,.849,2.377,w-.119,i+(3 if cafe else 12),False)
        if i!=int(cafe):
            box(x,-2.366,1.639,.072,.109,1.581,'teal')
            box(x,-2.36,1.927,w,.098,.068,'teal')
        if cafe:
            if i==0:
                beam((-2.76,-2.474,1.865),(-.916,-2.51,.998),.189,'oak')
            drum(x,-1.362,.732,.071,.888,'iron',N=8)
            drum(x,-1.362,1.18,.512,.079,'oak','board',N=10)
            drum(x+.222,-1.526,1.339,.109,.232,'lime',N=7)
        else:
            shelves(x,-1.036,.337,i+4)
            box(x,-2.22,.778,w+.046,.539,.113,'beam')
    if not cafe:
        beam((.968,-2.447,2.268),(2.786,-2.478,1.198),.177,'teal')
        spill(1.672,-2.578,-.017,.938,10,21)
    else:
        box(2.385,-2.417,1.435,.58,.111,1.233,'teal',f='win2',ang=(-8,-13,0))

def build(emit,recipes,iron_lantern,flower,pier):
    start()
    for inn,tag in [(False,'Floor_Shear'),(True,'Floor_GuttedInn')]:
        breached(inn,flower)
        if inn:
            # Reverse the collapse without mirroring any other part of the inn.
            sq.verts[:]=[(-x,y,z) for x,y,z in sq.verts]
            sq.faces[:]=[tuple(reversed(f)) for f in sq.faces]
        emit(tag)
    lancets(flower,pier)
    emit('Floor_Lancets')
    collapsed(False)
    emit('Floor_Fallen')
    collapsed(True)
    emit('Base_Dispensary')
    rafters()
    emit('Roof_Rafters')
    awning_remnant()
    emit('Trim_Remnant')
    # The projecting rose standard clings to the last surviving pier.
    beam((-2.818,-2.227,2.881),(-2.793,-2.834,2.822),.086,'iron')
    beam((-2.825,-2.336,2.411),(-2.803,-2.708,2.798),.056,'brass')
    box(-2.799,-2.773,2.819,.912,.074,.067,'brass')
    front(-2.795,-2.78,2.163,.765,1.305,'briar',.064)
    beam((-2.831,-2.366,.687),(-2.815,-2.798,1.475),.063,'oak')
    emit('Trim_Standard')
    storefront(False,iron_lantern)
    emit('Base_Shattered')
    storefront(True,iron_lantern)
    emit('Base_Patisserie')

    def variant(label,model,**swaps):
        src=recipes[model]
        assert set(swaps)<=set(t for t,z in src['pieces'])
        recipes[label]={'scale':list(src['scale']),
                        'pieces':[[swaps.get(t,t),z] for t,z in src['pieces']]}
    variant('Lantern Tavern Ruin','Lantern Tavern',Floor_HalfTimber='Floor_GuttedInn')
    variant('Rose Hall Ruin','Rose Hall',Floor_Rosery='Floor_Lancets')
    variant('Vintner Ruin','Vintner',Base_Sundries='Base_Shattered',Floor_Rosery='Floor_Shear')
    variant('Rose Cafe Ruin','Rose Cafe',Base_Cafe='Base_Patisserie')
    variant('Apothecary Ruin','Apothecary',Base_Apothecary='Base_Dispensary',
            Trim_Herbalist='Trim_Remnant',Roof_Rubble='Roof_Rafters')
    variant('Goldsmith Ruin','Goldsmith',Floor_Rosery='Floor_Fallen',
            Trim_Swags='Trim_Standard',Roof_Rubble='Roof_Rafters')
    variant('Lodgings Ruin','West Lodgings',Floor_Braced='Floor_Shear')
    variant('Canal House Ruin','Canal House',Floor_Braced='Floor_Shear')
    variant('Glasshouse Ruin','Glasshouse',Base_Sundries='Base_Shattered',Floor_Orchard='Floor_Lancets')
    variant('Lodgings Collapse','East Lodgings',Floor_Gallery='Floor_Fallen',
            Trim_Balcony='Trim_Standard',Roof_Rubble='Roof_Rafters')

