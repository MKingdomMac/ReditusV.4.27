"""Great Tower exterior. Run with Blender 4.5 in background mode.
The origin is the centre of the threshold. +Y goes into the building.
The stonework, rose window, and timber staging share this reference point.
"""
from pathlib import Path
exec((Path(__file__).parent/'Craft.py').read_text(encoding='utf-8-sig'))
rng.seed(7231)
black='241822'; joint='45302d'; iron='362329'; dark='452725'
rock='946045'; honey='c38858'; pale='dda76c'; mortar='49302b'
sienna='89432c'; rope='e29b50'; tan='ba7542'; teak='824322'
def slab(x,y,z,w,d,h,c,chip=3):
    # A cut plane on the long visible arrises catches the afternoon light.
    a=min(chip, .18*h, .12*d, .1*w)
    def ring(z,r):
        i=w/2-r;j=d/2-r;k=min(i,j, a*rand(.83,1.2))
        return [(x+p,y+q,z) for p,q in [(-i+k,-j),(i-k,-j),(i,-j+k),(i,j-k),(i-k,j),(-i+k,j),(-i,j-k),(-i,-j+k)]]
    A=ring(z-h*.5,0);B=ring(z+h*.5-a,0);C=ring(z+h*.5,a)
    face(A[::-1],paint(c,.59));face(C,paint(c,1.18))
    for i,m in enumerate([1.12,1,.92,.76,.83,.78,.79,.92]):
        face([A[i-1],A[i],B[i],B[i-1]],paint(c,m))
        face([B[i-1],B[i],C[i],C[i-1]],paint(c,m*1.24))
def circle(x,y,z,r,c,g=0,n=40):
    face([(x+r*cos(2*pi*i/n),y,z+r*sin(2*pi*i/n)) for i in range(n)],c,g)
def poly(y,pts,c,g=0):
    face([(x,y,z) for x,z in pts],c,g)
def path(y,pts,w,c):
    for (x,z),(u,v) in zip(pts,pts[1:]):beam((x,y,z),(u,y,v),w,c,w*.53)
def segment(x,y,z,r,R,a,b,d,c,g=0):
    p=[(x+t*cos(j),y,z+t*sin(j)) for t,j in [(r,a),(R,a),(R,b),(r,b)]]
    face(p,c,g)
    if d>0:
        for i in (0,1,2,3):
            u,v=p[i-1],p[i]
            face([v,u,V(u)+Y*d,V(v)+Y*d],paint(c,.65))
def fracture(x,y,z,s,shade):
    path(y,[(x,z),(x-6*s,z-9*s),(x-2*s,z-11*s),(x-12*s,z-23*s)],max(1.1,s*2.1),shade)
    path(y,[(x-6*s,z-9*s),(x-12*s,z-8*s)],1.4,shade)
def wall():
    box(0,306,645,620,604,1290,joint)
    for i in range(44):
        z=i*29+14.5
        low=z<280
        course=rand(.87,1.08)
        for side in [0,1,2,3]:
            u=-309
            while u<309:
                width=rand(41,80)
                if u==-309 and (i+side)%2:width*=.51
                if 309-u<width+19:width=309-u
                mid=u+width*.5
                c=paint(choice([rock,'ab7654','936045','80533b','a06443','774939']),course*rand(.82,1.12))
                if side==0:
                    depth=rand(5,10.5)
                    box(mid,5-depth*.5,z,width-1.9,depth,26.8,c)
                    if rng.random()<.78:
                        box(mid,4.6-depth,z+11,width-3,1.3,3.5,paint(c,1.23))
                    if rng.random()<.46:
                        box(mid+rand(-.2,.2)*width,4-depth,z-10,width*.42,1.3,4.1,paint(c,.63))
                    if rng.random()<.09:fracture(mid,3-depth,z+12,rand(.6,1),joint)
                elif side==2:box(mid,608,z,width-2,9,26.6,paint(c,.76))
                else:box(309 if side==1 else -309,mid+306,z,10,width-2,26.8,paint(c,.85 if side==1 else 1))
                u+=width
    # Quoins and battered foundations.
    for s in [-1,1]:
        for y in (12,601):
            for i in range(34):
                slab(s*298,y,19+i*38,57 if i%2 else 72,55 if i%2==0 else 68,36.7,paint(choice([honey,'b68a60','bf9168']),rand(.76,1.18)),4)
            for j,(w,h) in enumerate([(92,22),(86,21),(75,20)]):
                slab(298*s,y,j*21+10.5,w,w,20,paint(pale,.85-j*.1))
    for k in (-1,1):
        for j in range(3):slab(k*(153+71*j),-14,19,69,48,36,paint(honey,rand(.67,1.08)))
    for z in (303,620,1025,1266):
        box(0,306,z-21,655,665,26,joint)
        box(0,306,z-12,673,676,13,rock)
        box(0,306,z,691,691,14,mortar)
        for i in range(13):
            for y in (-29,641):
                slab((i-6)*53,y,z+3,52,43,24,paint(choice([pale,'c29069',honey]),rand(.8,1.09)))
            for s in (-1,1):
                box(s*327,20+i*47.6,z+3,46,46,24,paint(honey,rand(.86,1.24)))
        box(0,306,z+16,692,695,5,pale)
        box(0,306,z+23,652,653,9,'734132')
        for i in (-1,1):
            for y in (-20,628):
                slab(i*302,y,z+5,96,86,32,paint(pale,.9))
                slab(i*302,y,z+20,105,95,8,pale)
wall()
# Cream masonry frames, dark leaded joints and hot glass.
def lancet(x,z):
    y=-11
    for w,d,col,gl in [(66,0,black,0),(61,2,honey,0),(51,5,joint,0),(42,7,iron,0),(37,9,'ff8322',.29)]:
        h=137
        p=[(x-w,z),(x+w,z),(x+w,z+h),(x+w*.81,z+h+w*.70),(x+w*.42,z+h+1.35*w),(x,z+h+1.85*w),(x-w*.42,z+h+w*1.35),(x-w*.81,z+h+.7*w),(x-w,z+h)]
        poly(y-d,p,col,gl)
    for i in range(-1,2):
        for j in range(3):
            box(x+i*24,-21,z+23+j*44.5,20.5,2,41,choice(['ffac4a','ffa33a','ffbf5e','ffa02e']),g=rand(.19,.32))
    for t in (-1,1):
        for j in range(4):slab(x+t*54,-19,z+17+34*j,16,24,32,paint(honey,rand(.81,1.15)),2)
        path(-27,[(x+t*55,z+136),(x+t*48,z+168),(x+t*28,z+203),(x,z+238)],14,paint(honey,1.14))
        path(-24,[(x+t*35,z+131),(x+t*20,z+157),(x,z+171)],3.6,'7d3217')
        path(-25,[(x,z+6),(x+t*22,z+45),(x,z+85),(x+t*22,z+120),(x,z+168)],2.8,'873919')
    beam((x,-24,z+135),(x,-24,z+205),3,'8c3d25')
    slab(x,-22,z-5,140,40,16,honey)
    slab(x,-23,z-14,113,29,8,rock)
    slab(x,-28,z+229,19,17,23,pale)
for s in (-1,1):
    for z in (46,352):lancet(s*200,z)
def arched(x,z,board=False):
    for y,w,c,g in [(-10,37,'422828',0),(-12,32,honey,0),(-15,25,black,0),(-18,21,('4b2922' if board else 'ff9e2a'),(0 if board else .3))]:
        poly(y,[(x-w,z),(x+w,z)]+[(x+w*cos(i*pi/12),z+53+w*sin(i*pi/12)) for i in range(13)],c,g)
    for j in range(7):
        segment(x,-23,z+53,26,36,j*pi/7+.023,(j+1)*pi/7-.023,12,paint(honey,rand(.72,1.31)))
    for s in [-1,1]:box(x+s*30,-18,z+26,10,11,52,honey)
    slab(x,-19,z-4,85,30,13,honey)
    if board:
        for j in (0,1):beam((x-25,-25,z+4+j*30),(x+23,-25,z+38+j*24),11,paint(tan,1+j*.2),16)
    else:
        box(x,-20,z+32,3,2,65,sienna)
        box(x,-20,z+49,39,2,3,sienna)
        for j in [-1,1]:box(x+10*j,-21,z+24,15,2,43,'ffbb53',g=.37)
for row,z in enumerate([720,901,1127]):
    for i,x in enumerate([-185,-62,62,185]):arched(x,z,(row,i) in [(0,0),(1,3),(2,3)])
    for s in [-1,1]:
        for y in (169,440):
            box(s*316,y,z+32,9,63,98,joint)
            box(s*321,y,z+31,5,40,75,'dc812a',g=.25)
            box(s*323,y,z-11,14,73,14,honey)
# The open ruin on top. Broken courses rise into an exposed pair of stone piers.
box(0,304,1294,600,580,12,rock)
for i in range(14):
    for j in range(14):
        box((i-6.5)*42,31+42*j,1301,41,41,5,paint(sienna,rand(.73,1.16)))
for side in range(4):
    for i,height in enumerate([4,4,3,2,1,1,1,2,2,2,4,5,5]):
        if side:height=rng.randint(1,4)
        if side==1 and 2<=i<=4:continue
        for j in range(height):
            p=(i-6)*46+7*(j%2)
            x,y=[(p,6),(300,p+305),(p,608),(-300,p+305)][side]
            slab(x,y,1309+j*22,45,39,21,paint(choice([sienna,'b34c26','bb6932']),rand(.81,1.18)),2)
for i,(x,y,h) in enumerate([(-158,57,13),(168,57,14),(-234,490,6),(238,484,9)]):
    for j in range(h):
        slab(x,y,1315+j*27,46+7*(j%2),55,26,paint(honey,rand(.68,1.09)))
    for z in (1355,1432,1514,1626):
        if z<1305+h*27:box(x,y,z,56,59,7,iron)
beam((-210,46,1495),(225,46,1499),27,teak,25)
beam((-205,32,1503),(226,32,1507),2.8,tan,5)
for x in [-175,-168,-161,-154,155,163,170,178]:
    box(x,52,1498,5,71,36,rope)
for i in (-1,1):
    for j in range(5):slab(i*301,8,1309+j*29,54,63,27,paint(honey,rand(.76,1.2)))
    slab(i*301,8,1453,66,69,15,pale)
# The terrace, stair tower and roof use the same threshold as their origin.
# Keep the catch floor under missed scaffold jumps. The opening between
# the four shoulders matches the cut in the cornice in Court.py.
hull(0,293,572,660,674,1152)
for x0,x1,y0,y1 in [(-330,-95,-44,630),(75,330,-44,630),(-95,75,-44,180),(-95,75,562,630)]:
    hull((x0+x1)/2,(y0+y1)/2,1198,x1-x0,y1-y0,100)
emit('GreatTower')
# A separate leaded-glass relief, centered over the doors.
cz=467
circle(0,-12,cz,144,joint,0,64)
for j in range(32):
    a=j*pi/16
    segment(0,-37,cz,114,139,a+.008,a+pi/16-.008,26,paint(choice([pale,honey,'d8a677']),rand(.78,1.11)))
circle(0,-24,cz,115,black)
circle(0,-25,cz,109,'8e421a',.26,64)
for i in range(24):
    u=2*pi*i/24
    for r,R in [(2,72),(73,96),(97,108)]:
        segment(0,-26,cz,r,R,u+.011,u+pi/12-.011,0,choice(['ff9f35','ffaf41','ffb445','ff972a','ffc25c']),.32)
for j in range(4):
    a=pi*.5*j
    slab(134*cos(a),-36,cz+134*sin(a),23,26,21,'d9ac74')
def piece(depth,points,c,g=0):
    poly(-depth,[(x,z+cz) for x,z in points],c,g)
def vein(depth,points,w,c):
    path(-depth,[(x,z+cz) for x,z in points],w,c)
# Rose profile cut from dark, ruby and vermilion panes.
maroon='410f1a'
vein(31,[(-18,-103),(-9,-72),(3,-41),(8,-11),(6,18)],9,maroon)
vein(32,[(1,-48),(-23,-18),(-49,-5)],5,maroon)
vein(32,[(-5,-61),(23,-39),(56,-33)],5,maroon)
piece(33,[(-9,-39),(-30,-35),(-52,-27),(-68,-4),(-80,4),(-52,10),(-31,5),(-15,-10)],maroon)
piece(33,[(0,-59),(23,-59),(48,-53),(62,-34),(80,-23),(60,-18),(41,-16),(23,-22),(8,-32)],maroon)
piece(34,[(-19,-29),(-57,-4),(-71,3),(-48,5),(-27,-3)],'a72b1c',.09)
piece(34,[(10,-44),(30,-38),(72,-24),(50,-22),(33,-23)],'bd3d1b',.08)
vein(35,[(-6,-43),(-33,-21),(-62,-3)],2.9,'c66124')
vein(35,[(-1,-55),(31,-38),(58,-31)],3.3,'c66124')
piece(35,[(4,12),(-13,20),(-29,42),(-49,54),(-43,73),(-26,79),(-14,90),(12,87),(21,80),(39,79),(48,59),(69,43),(51,39),(37,16),(21,10)],maroon)
piece(36,[(-42,55),(-27,47),(-6,32),(14,30),(37,43),(62,44),(41,53),(13,47),(-10,51),(-20,57),(-33,72)],'87131e',.08)
piece(36,[(-14,79),(-29,73),(-17,61),(-1,52),(24,50),(42,58),(36,70),(23,77),(23,63),(12,57),(-9,65)],'bc2025',.09)
piece(36,[(-14,77),(-6,85),(10,83),(19,75),(15,67),(-8,71),(5,77),(9,74),(14,77)],'f45229',.04)
piece(37,[(-20,39),(-7,30),(12,28),(37,39),(22,21),(10,17),(-7,24)],'9f1820')
vein(38,[(-42,61),(-34,73),(-22,74),(-15,65),(2,57),(16,56)],3.2,'f45730')
vein(38,[(1,37),(27,46),(50,48)],3.6,'d32f1c')
vein(38,[(-10,80),(6,82),(19,75)],2.5,'f46538')
# A recessed portal with a sliver of warm light between the two leaves.
slab(0,-16,134,253,38,267,'372125')
box(0,-37,118,183,4,232,'b5541b',g=.38)
for i in range(12):box(0,-40,i*18+10,165,2,18.5,paint('ffac36',1.-i*.057),g=.29)
for s in (-1,1):
    for i in range(7):
        slab(s*113,-22,18+i*33,36,51,31,paint(honey,rand(.84,1.28)),3)
    slab(s*113,-24,16,47,58,31,pale)
    slab(s*113,-24,233,45,61,17,pale)
for k in range(7):
    slab((k-3)*40,-29,254,39,57,32,paint(honey,rand(.83,1.14)),3)
slab(0,-32,256,46,61,44,pale)
slab(0,-39,6,214,65,12,honey,2)
for s in [-1,1]:
    def loc(u,z,depth=0):return (s*(91-.72*u+.694*depth),-42-.694*u-.72*depth,z)
    def board(u,z,w,h,c,t,d):box(*loc(u,z,d),w,t,h,c,a=s*.767)
    board(41,118,82,221,black,8,0)
    for j in range(7):
        q=6+j*11.6
        board(q,118,10.7,218,paint(choice([teak,'a65c32','754021']),rand(.84,1.14)),4,6)
        board(q-4,119,1.6,217,paint(honey,.81),1.5,8)
    for i in (18,57,163,212):
        board(40,i,79,10,iron,5,10)
        board(40,i+4,79,1.8,'997253',2,13)
        for u in [9,35,71]:bar(loc(u,i,13),loc(u,i,17),2.4,rope,6)
    board(69,97,14,24,black,6,11)
    for j in range(14):
        a=2*pi*j/14;b=2*pi*(j+1)/14
        bar(loc(66+10*cos(a),90+12*sin(a),17),loc(66+10*cos(b),90+12*sin(b),17),2.5,'edaa59',6)
    bar(loc(66,103,14),loc(66,103,23),4,gold,8)
hull(0,-63,113,212,102,233)
emit('GreatPortal')
# Salvaged timber scaffold. Staggered braces, pegged stairs and rope bindings.
def lash(x,y,z,r):
    for i in range(4):
        rod(x,y,z-9+i*5,4.3,r+3.2,paint(rope,rand(.67,1.05)),n=8)
    beam((x-10,y-r-4,z-11),(x+9,y-r-4,z+11),4,rope)
def logpost(x,y,t):
    radius=rand(11.9,15.1)
    rod(x,y,1,t,radius,teak,radius*.89,n=8)
    for j in (-.66,.3):
        for l in range(11):
            start=l*t/11.+7
            beam((x+radius*j,y-radius*.83,start),(x+radius*j+rand(-2,2),y-radius*.86,start+rand(30,88)),3,paint(tan,rand(.65,1.26)))
    for k in range(10):
        height=38+k*169
        if height<t-15:lash(x,y,height,radius)
    slab(x,y,13,43,43,26,rock)
# Three pairs of switchbacks. The physical ramp under each run meets both decks
# flush. The landing extends across both lanes only beyond the centre guard.
H=1304/6
yf,yb=181,465
run=yb-yf
for x in (355,614):
    for y in (54,324,580):
        logpost(x,y,rand(1399,1488)+(213 if y>300 else 0))
for y in (181,465):
    logpost(484,y,1594 if y>300 else 1380)
# Decks, lashings, edge planks and handrails.
for j in range(8):
    z=j*H
    back=j%2
    y=523 if back else 117
    deep=116 if back else 128
    x1=484 if not j else 356
    x2=612
    w=x2-x1
    for i in range(6):
        q=y-deep/2+(i+.5)*deep/6
        box((x1+x2)/2,q,z-5,w,deep/6-1,10,paint(wood,rand(.88,1.25)))
        box((x1+x2)/2,q-8,z+.12,w,1.8,.6,tan)
        for x in (x1+13,x2-13):rod(x,q,z-.4,1.2,1.7,iron,n=6)
    hull((x1+x2)/2,y,z-9,w,deep+.6,18)
    if j:
        for dy in (-1,1):
            box((x1+x2)/2,y+dy*(deep/2-10),z-18,w+8,16,18,teak)
    if j==6:
        # Crossing to the entrance is level. Continue up the outside ramp
        # to the separate launch ledge for the three treasure jumps.
        beam((360,54,z-3),(360,181,z-3),9,tan)
    if j==7:
        for ht in (25,57):beam((610,459,z+ht),(610,580,z+ht),7,wood)
        beam((358,465,z),(358,580,z),8,tan)
        for x in (375,454):
            box(x,460,z-13,11,41,16,teak)
        for k in range(2):
            box(419,449+10*k,z-5,126,9,10,wood)
        hull(419,454,z-9,126,23,18)
        hull(420,441,z+56,125,9,125)
        beam((357,441,z+38),(484,441,z+38),6,rope)
    for dy in (-1,1):
        q=y+dy*deep*.5
        if (back and dy==1) or (not back and dy==-1 and j):
            for v in (22,61):
                beam((max(x1,355),q,z+v),(x2,q,z+v),6,paint(wood,1.27 if v>40 else .91))
    for x in (x1,x2):
        if (350<=x<=360 and j!=6) or x>600:
            bar((x,y-deep*.5,z+57),(x,y+deep*.5,z+57),3,rope,7)
    lantern(592 if j!=6 else 369,566 if back else 64,z+63,.66)
    if j==7:break
    # Even runs climb away from the camera, odd runs return toward it.
    sign=1 if not back else -1
    x=548 if not back else 420
    ya=yf if not back else yb
    end=ya+sign*run
    angle=atan2(sign*H,run)
    half=7.
    hull(x,(yf+yb)/2+half*sin(angle),z+H/2-half*cos(angle),128,math.hypot(H,run)+1,half*2,pitch=angle)
    for k in range(16):
        y0=ya+sign*(k+.5)*run/16
        h=z+H*(k+.5)/16
        box(x,y0,h-5,126,run/16+1,10,paint(wood,rand(.93,1.29)))
        box(x,y0-sign*7.6,h,125,3,1.1,paint(rope,rand(.79,1.05)))
        for side in (-1,1):
            rod(x+side*50,y0,h-.6,1.1,1.7,iron,n=6)
        if k%4==2:box(x+rand(-21,21),y0,h+.2,rand(19,44),2,.6,'633224')
    for side in (-1,1):
        edge=x+side*60
        for b,w,c in [(-18,13,teak),(57,7,tan),(26,4,rope)]:
            beam((edge,ya,z+b),(edge,end,z+H+b),w,c)
        for k in (0,.5,1):
            q=ya+sign*run*k
            rod(edge,q,z+H*k-18,81,5.3,wood)
            rod(edge,q,z+H*k+47,7,5.9,rope,n=7)
    for k in range(2):
        a,b=(56,323) if k==0 else (323,579)
        beam((617,a,z+21),(617,b,z+H-11),12,paint(tan,.89),14)
        if j%2==1:beam((617,b,z+21),(617,a,z+H-11),11,teak)
    if back:
        beam((355,578,z),(614,578,z+H),17,teak)
        beam((614,578,z),(355,578,z+H),12,tan)
    else:
        beam((353,53,z+32),(470,53,z+H-20),13,teak)
        beam((354,52,z+H-26),(471,52,z+29),10,tan)
        if j:
            beam((617,54,z+H-22),(490,54,z+26),12,teak)
    for x0 in (354,614):
        for q in (54,580):
            lash(x0,q,z+30,14)
            box(x0,q-14,z+10,27,4,13,iron)
            pin(x0,q-18,z+10,gold)
# Tall collision rails prevent walking off an upper storey or shortcutting turns.
hull(614,316,641,14,536,1294)
hull(614,317,1441,14,537,317)
hull(354,316,615,12,540,1230)
hull(354,299,1382,12,229,318)
hull(354,501,1320,12,176,180)
hull(484,323,801,12,280,1620)
hull(484,580,801,264,16,1620)
hull(419,54,695,130,14,1402)
hull(551,54,799,127,14,1200)
# The foot of the scaffold. Open at the right-hand lane.
for j in range(4):
    box(548,40-j*20,1,124,19,3,paint(wood,rand(1.,1.35)))
    for x in (495,599):rod(x,42-j*20,2,1,2.2,iron)
keg(405,-12,1,21,44)
keg(448,14,1,16,37)
hull(420,0,24,72,48,49)
box(430,42,91,61,13,85,ruby)
gem(430,33,91,17,cream)
# The patched pennant still marks the top, on the outer post.
rod(614,580,1369,217,6,wood)

for j in range(22):
    a=j*6.1;u=614+a
    z=1534-.58*a+12*cos(a*.084)
    cut=12 if j in [8,13,15,19] else 0
    h=68-j*2.15+rand(-4,3)-cut
    box(u,580+6*cos(j*.4),z+h*.5,7,4,h,paint('9d2033',.91+.26*sin(j*.55)))
    box(u,577+6*cos(j*.4),z+h-6,7,3,3,'d78042')
for j in range(79):
    s=choice([-1,1])
    x=s*rand(281,373) if j<43 else rand(373,461)
    y=rand(-98,11)
    r=rand(6,32)
    c=choice([honey,rock,pale,'775445','8d634d','b57854'])
    u=rand(-2,2)
    a=[];b=[]
    for k in range(6):
        t=k*pi/3+u
        a.append((x+r*cos(t),y+.9*r*sin(t),-1))
        b.append((x+r*.66*cos(t+.1),y+r*.55*sin(t+.1),rand(.34,1.1)*r))
    for k in range(6):face([a[k-1],a[k],b[k],b[k-1]],paint(c,rand(.52,1)))
    for k in range(6):face([b[k-1],b[k],(x,y,r*1.17)],paint(c,rand(.79,1.17)))
emit('GreatScaffold')
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        area.spaces.active.shading.color_type='VERTEX'
        area.spaces.active.region_3d.view_distance=25
        area.spaces.active.region_3d.view_location=(1.2,3,7.8)
bpy.ops.object.select_all(action='DESELECT')
(out/'GreatTowerGeometry.json').write_text(json.dumps(meta))
bpy.ops.wm.save_as_mainfile(filepath=str(out/'GreatTower.blend'))
