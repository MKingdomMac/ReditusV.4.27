"""Rose Spillway. Build in an empty Blender 5.2 background process.
The pivot sits at the pool surface. Local -Y is the front. 1 unit = 1 metre.
"""
from pathlib import Path
import bpy, math, random, struct, zlib
from math import pi, tau, cos, sin, hypot, atan2
from mathutils import Vector
out = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
rng = random.Random(748)
R = rng.randrange
def palette(colors, alpha=255):
    return [bytes.fromhex(h)+bytes([alpha]) for h in colors.split()]
clay = palette("211724 36212a 502832 703739 954239 b65237 d97346 eb9c5a ffb875")
stone = palette("1d1926 3e2931 674335 91553d b87147 d8945d edb273 ffdb98 fff4cf")
cool = palette("0e1223 171b2a 292635 3f3540 53454d 74605a 97806d c79c73 f8cc8a")
leaf = palette("101928 172a29 214332 376038 598436 86a532 b7c944 f1de6d fff6a8")
copper = palette("1d1525 341e29 562832 88402f b45c33 db803c f4b957 ffdf8c fff6cb",129)
green = palette("13192b 152833 204148 275957 34766b 56a08a 87c5a1 c7da94 ffe6b6",146)
wet = palette("0c1323 112438 1b3745 2a4f55 3a6962 548574 94b583 c6d195 f6eeb0")
foam = palette("092236 0e3c4a 155268 207886 3b9faa 6dcbd0 a3e9e1 e4fffa fffff5")
clear=bytes(4)
N=512
sheet=[clear]*(N*N)
tiles={}
def patch(name,x,y,w,h,c=clear):
    global X,Y,W,H
    tiles[name]=X,Y,W,H=x,y,w,h
    rect(0,0,W,H,c)
def pix(x,y,c):
    x,y=round(x),round(y)
    if 0<=x<W and 0<=y<H:sheet[(Y+y)*N+X+x]=c
def rect(x,y,w,h,c):
    for j in range(y,y+h):
        for i in range(x,x+w):pix(i,j,c)
def line(x,y,u,v,c):
    n=max(1,round(abs(u-x)),round(abs(v-y)))
    for j in range(n+1):pix(x+(u-x)*j/n,y+(v-y)*j/n,c)
def blob(x,y,a,b,p,k):
    for j in range(-b,b+1):
        for i in range(-a,a+1):
            d=(i/a)**2+(j/b)**2+sin(.71*i+.87*j)*.23+cos(.45*i-1.38*j)*.22
            if d<1:pix(x+i,y+j,p[min(8,max(0,k+int(d<.52)-int(d>.81)+R(-1,2)))])
def stud(x,y):
    x,y=round(x),round(y)
    rect(x-2,y-1,5,4,copper[0]);rect(x-1,y-2,3,5,copper[1])
    rect(x-1,y-1,3,3,copper[4]);rect(x-1,y-1,2,2,copper[6]);pix(x-1,y-1,copper[8])
def block(x,y,w,h,p,k,chips=1):
    rect(x,y,w,h,p[0])
    rect(x,y,w-1,h-1,p[k-2])
    rect(x+1,y,w-3,h-3,p[k+1])
    rect(x+1,y+1,w-3,h-3,p[k])
    rect(x+w-3,y+2,2,h-4,p[k-1])
    rect(x+2,y+h-3,w-6,1,p[k-1])
    for _ in range(w*h//18):
        a=x+R(1,w-3);b=y+R(1,h-2)
        rect(a,b,R(1,4),1,p[k+R(-1,2)])
    for _ in range(chips):
        a=x+R(2,w-4);b=y+R(1,h-3)
        line(a,b+1,a+2,b+1,p[k+1]);rect(a,b,2,1,p[k-2])
    rect(x+2,y,R(1,w//2),1,p[k+2])
    for a,b in [(x,y),(x+w-2,y+h-2)]:
        rect(a,b,R(1,3),R(1,3),p[1])
def moss(x,y,w,h):
    for j in range(w//2):
        a=x+R(w)
        b=y+round(1.8*sin(a*.42))
        r=R(2,h)
        blob(a,b+r//3,R(2,6),r,leaf,R(1,4))
        rect(a-1,b-r//2,2,1,leaf[R(4,7)])
def wall(p,k,bw,bh):
    for row,y in enumerate(range(0,H,bh)):
        for x in range(-bw//2*(row%2),W,bw):
            block(x,y,bw,bh,p,k+R(-1,2),max(1,bw//11))
patch('brick',4,4,146,108)
wall(clay,4,24,12)
for i in range(11):blob(R(W),R(H),R(2,6),R(2,6),stone,3)
patch('pier',158,4,74,144)
wall(stone,4,37,24)
for a in (8,52,66):
    for k in range(11):
        line(a-k//4,1+k,a-k//4,2+k,stone[2])
moss(0,136,74,10)
patch('shadow',4,120,146,100)
wall(cool,3,24,12)
for i in range(11):blob(R(W),R(H),R(1,4),R(6,28),wet,1)
for n in range(4):
    patch('wedge'+str(n),4+n*48,228,40,48)
    block(0,0,W,H,stone,[5,5,4,6][n],13)
    for i in range(5):blob(R(W),R(H),R(2,6),R(2,4),stone,4)
    for y in range(R(8,17)):
        x=12+n*4+y//3+int(sin(y*.73)*2)
        pix(x,y,stone[2]);pix(x+1,y,stone[6])
    if n==2:moss(18,0,18,7)
patch('slate',158,156,74,64)
wall(cool,4,37,16)
patch('lintel',4,284,142,25)
wall(stone,5,47,25)
for a in range(4):rect(1,a,W-3,1,stone[[2,7,5,4][a]])
patch('moss',4,317,142,42)
wall(cool,4,36,21)
for a in range(15):blob(R(W),R(H),R(2,9),R(3,14),wet,2)
moss(0,3,140,14)
patch('band',4,367,135,18,green[1])
for i,k in enumerate([0,7,5,3,4,4,4,3,3,4,4,4,3,3,2,5,1,0]):rect(0,i,W,1,green[k])
for i in range(18):blob(R(W),R(H),R(1,8),R(1,5),copper,3)
for x in range(6,134,20):stud(x,8)
patch('copper',4,393,132,14,copper[2])
for j,k in enumerate([1,6,7,5,4,4,3,2,2,3,4,5,2,0]):rect(0,j,W,1,copper[k])
for i in range(7):blob(R(W),R(H),R(2,5),R(1,4),green,3)
patch('gate',240,4,168,72,copper[1])
for a in (1,57,113):
    rect(a,1,54,69,green[2]);rect(a+1,2,52,65,green[3]);rect(a,0,55,2,copper[5])
    for k in range(26):blob(a+R(53),R(66),R(2,8),R(2,11),copper,R(1,4))
    for x in (a+6,a+47):
        for y in (8,27,47,62):stud(x,y)
    for i in range(9):rect(a+R(50),52+R(9),1,R(4,14),copper[R(1,4)])
    rect(a,69,55,2,copper[0])
patch('chain',416,4,14,112)
for y in range(-1,H,14):
    rect(3,y,8,11,copper[0]);rect(4,y+1,6,8,copper[5]);rect(5,y+2,4,6,copper[1])
    rect(5,y+7,4,8,copper[2]);rect(6,y+7,1,8,copper[6])
patch('rim',439,4,66,54,green[2])
for x in range(66):
    k=[0,2,6,4,3,2,4,6,3,1,0][min(10,x//6)]
    rect(x,0,1,H,copper[k])
for i in range(14):blob(R(W),R(H),6,3,green,3)

# The wheel is painted as a cutout. Its rim and spindle have real depth.
patch('wheel',240,124,176,176)
for y in range(H):
    for x in range(W):
        u=x-87.5;v=87.5-y;r=hypot(u,v);a=atan2(v,u)
        light=cos(a-2.14)
        tint=sin(.06*x+.14*y)+sin(.32*x-.17*y)+.67*cos(.23*y+.02*x)
        p=green if tint>.39 else copper
        if 72<r<87:
            base=[0,2,6,5,4,4,3,3,4,4,5,7,6,3,1][int(r-72)]
            pix(x,y,p[max(0,min(8,base+round(1.3*light)))])
        elif r<74:
            theta=(a+.73*sin((r-29)*.059)-.023*r+pi/4)%(pi/2)-pi/4
            d=theta*r
            w=6+4*abs(cos((r-16)*.054))
            if abs(d)<w:
                k=0 if abs(d)>w-1.4 else 7 if d<2.9-w else 2 if d>w-4 else 4
                pix(x,y,p[min(8,max(0,k+round(light)))])
        if r<20:
            pix(x,y,copper[[4,6,5,5,6,6,7,5,3,2,0,2,4,6,5,4,4,7,2,0][int(r)]])
for j in range(12):
    a=j*pi/6
    stud(87+79*cos(a),87+79*sin(a))
patch('gear',247,308,118,118)
for y in range(H):
    for x in range(W):
        a=atan2(y-58,x-58);r=hypot(y-58,x-58)
        if r<46+11*(cos(24*a)>.02) and (r>38 or r<12 or abs(sin(4*a))<.27):
            k=2+(r>44)+(r>50)+(y<58)+int(r<41)
            pix(x,y,copper[k] if r<54 else copper[6])
patch('ivy',377,309,125,117)
for i in range(13):
    x=R(5,120);y=0
    for k in range(R(5,24)):
        a=x+R(-4,5);b=y+R(3,7)
        line(x,y,a,b,leaf[2]);x=a;y=b
        s=(-1)**k;v=R(2,6);j=R(2,5)
        for n in range(v*2):
            w=round(v*.67*sin(n*pi/(v*2)))
            line(x+s*n,y+n//2-w,x+s*n,y+n//2+w,leaf[j])
            pix(x+s*n,y+n//2-w,leaf[j+2]);pix(x+s*n,y+n//2+w+1,leaf[1])
        if y>99:break
patch('spray',170,435,168,69)
for i in range(62):
    a=R(12,W-12);b=R(14,66);k=R(3,7)
    if i<28:blob(a,b,8,R(2,6),foam,k)
    line(a-5,b,a+6,b,foam[k+1])
for i in range(50):
    a=R(W);b=R(15,51)
    rect(a,b,2,2,foam[7]);rect(a,b-R(4,16),1,2,foam[6])
patch('ripple',347,435,156,69)
for j in range(10):
    for i in range(95):
        a=tau*i/95;r=16+6*j
        if R(6)>1:line(75+r*cos(a)-1,33+r*.42*sin(a),75+r*cos(a)+4,33+r*.42*sin(a),foam[R(4,8)])
patch('black',5,416,64,84,cool[0])
patch('rock',80,416,74,84,cool[3])
for j in range(56):blob(R(W),R(H),R(3,12),R(2,5),cool,R(2,5))
moss(0,0,W,18)
# Pad the edges to keep mip colours separate on the atlas.
for x,y,w,h in tiles.values():
    for i in range(-3,w+3):
        for j in range(-3,h+3):
            if 0<=i<w and 0<=j<h:continue
            sheet[(y+j)*N+x+i]=sheet[(y+min(h-1,max(0,j)))*N+x+min(w-1,max(0,i))]
def png(name,size,data):
    def chunk(t,d):
        return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    buf=b''.join(b'\0'+b''.join(data[y*size:(y+1)*size]) for y in range(size))
    path=out/(name+'.png')
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',size,size,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(buf,9))+chunk(b'IEND',b''))
    return path
atlas=png('T_DH_Spillway',N,sheet)
# Seamless vertical stream with bands of dark clear water and short flecks of spray.
q=128
water=[]
for j in range(q):
    for i in range(q):
        x=i+round(1.3*sin(j*tau/q+sin(i/9)))
        d=sin(x*1.43)+sin(x*.49)+.6*sin(x*.22)+.5*cos(x*.81+j*tau/q)
        k=round(3.4+1.14*d+.33*sin(i*.11))
        if i<4 or i>123:k+=2
        water.append(foam[min(7,max(1,k))] if abs(i-63)<61+round(2*sin(3*j*tau/q)) else clear)
for _ in range(172):
    i=R(2,125);j=R(q)
    for m in range(R(3,20)):
        water[((j+m)%q)*q+i]=foam[7 if m<5 else 6]
flow=png('T_DH_SpringFlow',q,water)
V=[];U=[];F=[];slots=[]
def face(q,t,normal,uv=None):
    coords=uv or [(0,1),(1,1),(1,0),(0,0)]
    q=list(map(Vector,q))
    assert len(q)==len(coords)
    cross=(q[1]-q[0]).cross(q[2]-q[0])
    assert cross.length>.00001,(t,q)
    if cross.dot(Vector(normal))<0:q=q[::-1];coords=coords[::-1]
    F.append(list(range(len(V),len(V)+len(q))))
    V.extend(q)
    slots.append(int(t=='flow'))
    if t=='flow':
        U.extend([(u,1-v) for u,v in coords])
    else:
        X,Y,W,H=tiles[t]
        U.extend([((X+.5+u*(W-1))/N,1-(Y+.5+v*(H-1))/N) for u,v in coords])
def front(x,y,z,w,h,t):
    face([(x-w/2,y,z-h/2),(x+w/2,y,z-h/2),(x+w/2,y,z+h/2),(x-w/2,y,z+h/2)],t,(0,-1,0))
def box(x,y,z,w,d,h,t,side=None,top=None,tilt=0):
    def p(i,j,k):
        return (x+i*w*.5*cos(tilt)-k*h*.5*sin(tilt),y+j*d*.5,z+i*w*.5*sin(tilt)+k*h*.5*cos(tilt))
    for s in (-1,1):
        face([p(i,s,k) for i,k in [(-1,-1),(1,-1),(1,1),(-1,1)]],t,(0,s,0))
        face([p(s,j,k) for j,k in [(-1,-1),(1,-1),(1,1),(-1,1)]],side or t,(s,0,0))
        face([p(i,j,s) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]],top or side or t,(0,0,s))
def ring(x,y,z,r,thick,depth,n,side,cap,lo=0,hi=pi,cracks=False):
    for j in range(n):
        a=lo+(hi-lo)*j/n;b=lo+(hi-lo)*(j+1)/n
        t=(a+b)/2
        outer=r+thick
        fore=y-depth/2
        if cracks:
            fore+=R(-3,4)*.009
            outer+=R(-2,3)*.02
        def p(u,l,v):return (x+cos(u)*l,v,z+sin(u)*l)
        for h,s in [(fore,-1),(y+depth/2,1)]:
            face([p(b,r,h),p(a,r,h),p(a,outer,h),p(b,outer,h)],cap if not cracks else 'wedge'+str(j%4),(0,s,0))
        for k,s in [(outer,1),(r,-1)]:
            face([p(a,k,fore),p(b,k,fore),p(b,k,y+depth/2),p(a,k,y+depth/2)],side,(s*cos(t),0,s*sin(t)))
        for u,s in [(a,-1),(b,1)]:
            if cracks or (hi-lo<tau and (u==lo or abs(u-hi)<.00001)):
                face([p(u,r,fore),p(u,outer,fore),p(u,outer,y+depth/2),p(u,r,y+depth/2)],side,(-s*sin(u),0,s*cos(u)))
def disk(x,y,z,r,d,t):
    n=16
    for j in range(n):
        a=tau*j/n;b=tau*(j+1)/n
        def p(u,v):return (x+r*cos(u),v,z+r*sin(u))
        f=y-d/2;g=y+d/2
        face([p(a,f),p(b,f),p(b,g),p(a,g)],t,(cos(a),0,sin(a)))
        for v,s in [(f,-1),(g,1)]:
            face([(x,v,z),p(a,v),p(b,v)],t,(0,s,0),[(.5,.5),(.5+.5*cos(a),.5-.5*sin(a)),(.5+.5*cos(b),.5-.5*sin(b))])

# Buttresses extend to the submerged bed. The portal has an actual vaulted soffit.
box(0,1.19,-2.04,6.56,4.37,4.21,'shadow')
box(-4.56,1.76,-2,3.56,3.64,4.14,'slate')
box(0,2.69,2.24,6.24,1.49,4.54,'brick')
box(0,1.68,2.26,4.35,.6,4.68,'shadow')
for s in (-1,1):
    x=s*2.625
    box(x,1.03,1.25,1.35,3.64,2.64,'brick','pier','lintel')
    box(x,-.694,1.31,1.22,.49,2.72,'pier')
    box(x,1.024,3.6,1.37,3.61,2.22,'brick')
    box(x,-.654,3.79,1.14,.61,2.54,'pier')
    for z in (.58,2.66,4.37):box(x,-.706,z,1.286,.588,.205,'band')
    box(x,-.692,4.99,1.341,.8,.245,'lintel')
    box(x,-.71,.291,1.5,.79,.65,'moss')
ring(0,.63,2.63,1.96,.66,3.41,15,'shadow','pier',cracks=True)
# Brick spandrels meet the extrados of the arch. Uneven parapet courses.
for j in range(14):
    a=pi*j/14;b=pi*(j+1)/14
    l=2.595*cos(b);r=2.595*cos(a);zl=2.63+2.595*sin(b);zr=2.63+2.595*sin(a)
    for y,s in [(-.747,-1),(2.56,1)]:
        face([(l,y,zl),(r,y,zr),(r,y,5.49),(l,y,5.49)],'brick',(0,s,0),[(l/5.2+.5,(5.49-zl)/3),(r/5.2+.5,(5.49-zr)/3),(r/5.2+.5,0),(l/5.2+.5,0)])
box(0,.92,5.477,5.39,3.34,.115,'brick')
for s in (-1,1):
    box(s*2.712,1.01,5.114,1.194,3.585,.741,'brick','brick','pier')
    box(s*2.981,1.07,5.556,.713,3.29,.316,'brick','wedge1','pier')
    box(s*2.454,1.704,4.248,1.438,2.64,1.637,'slate','brick','pier')
for i in range(3):
    box(-2.192+i*.53,.93,5.906,.637,2.591,.45,'brick','slate','pier',.031)
box(-2.07,.56,6.231,.93,1.839,.297,'brick','pier','lintel',-.076)
box(-2.28,.641,6.412,.549,1.301,.228,'wedge1','brick','pier',.085)
for j in range(9):
    x=(j-4)*.688;z=5.565+R(-6,7)*.01
    box(x,.84,z,.691,3.46,.29,'wedge'+str(j%4),'brick','pier',R(-4,5)*.012)
    if j in [0,1,2,5,6,7]:
        box(x+.13,.63,z+.235,.632,2.657,.231,'brick','slate','pier',R(-6,7)*.019)
for x,y,z,w,h in [(-3.05,1,5.04,.609,.47),(3.08,.64,5.19,.557,.76),(-2.625,.49,5.32,.42,.62),(-1.17,.84,5.942,.69,.253),(1.97,1,5.95,.694,.51)]:
    box(x,y,z,w,2.35,h,'wedge2','brick','lintel',-.06)
# Low collapsed wing.
box(-4.58,2.23,1.01,3.03,1.7,2.06,'shadow')
box(-5.95,1.085,.733,.779,2.78,1.7,'brick')
box(-6.04,-.21,.782,.48,.576,1.579,'pier')
ring(-4.59,.917,1.5,1.18,.39,2.23,10,'slate','pier',-.07,2.49,True)
for j in range(10):
    x=-6.55+j*.361
    box(x,-.041+R(-5,5)/10,.252+R(0,41)*.01,.8,1.1,.68,'wedge'+str(j%4),'brick','rock',R(-5,6)*.13)
for x,y,z in [(-4.21,.44,1.15),(-3.72,.74,1.55),(-6.11,.31,1.753),(-6.47,.069,1.19)]:
    box(x,y,z,.816,1.57,.552,'brick','slate','pier',.39)
# Rusting lift gate and hanging iron chains. The actual opening is kept dark.
box(0,.1,2.548,3.475,.35,1.195,'gate','rim','band')
box(0,.12,1.062,3.74,1.27,1.77,'shadow')
for x in (-1.59,1.59):
    box(x,.065,1.907,.22,.631,3.198,'rim','copper')
    front(x,-.255,3.648,.115,2.018,'chain')
for x in (-1.12,1.12):
    front(x,-.089,3.677,.117,1.58,'chain')
    box(x,-.146,3.08,.259,.17,.232,'band')
# Bronze petal wheel set proud of the masonry and backed by an iron gear.
box(2.51,-1.04,2.104,1.124,.511,1.947,'gate','band')
for i,(x,y,z,w,h,angle) in enumerate([(3.54,.4,.57,.81,1.4,-.24),(3.61,-.94,.22,.92,.851,.213),(3.61,-1.94,.05,1.063,.549,.13),(4.24,-1.713,.056,.718,.541,.266),(-3.885,-.923,.294,.848,.922,.409),(-4.556,-1.206,.167,1.146,.546,-.19),(-5.81,-1.15,.114,.974,.533,-.255),(-5.41,-1.626,.021,.938,.56,.314),(-6.67,-.839,.03,1.105,.723,.5)]):
    box(x,y,z,w,1.352,h,'moss' if i%3 else 'wedge2','slate','rock',angle)
# Two ledges, side rubble and ferns. Most weathering comes from the pixel atlas.
box(0,-.17,.78,3.13,2.513,1.606,'moss','slate','rock')
box(0,-.34,1.542,3.318,2.332,.284,'moss','pier','rock')
box(0,-1.791,.232,3.05,1.508,.78,'rock','slate','moss')
for s in (-1,1):
    box(s*1.308,-1.036,1.658,.587,1.17,.361,'wedge1','moss','rock',s*.06)
    for i in range(4):
        x=s*(1.51+i*.516)
        box(x,-1.53+R(-26,19)/100,.475+R(-20,16)/100,.783,1.44,1+R(-23,32)*.01,'moss','slate','rock',R(-17,19)*.01)
    for i in range(6):
        x=s*(1.422+i*.367)
        box(x,-2.437+R(-31,39)*.01,.04+R(-8,12)*.01,.66,.913,.475,'rock','moss','rock',R(-3,4)*.11)
for x,y,z,w,h in [(1.02,-1.146,5.034,1.43,1.768),(-1.9,-1.136,5.337,1.18,1.172),(-3.024,-1.055,3.71,.618,1.421),(-4.145,-.377,2.78,1.4,.88),(-1.458,-1.697,1.399,.794,.82),(1.21,-1.692,1.161,.576,1.304),(-2.26,-2.647,.74,1.118,.796),(-5.86,-.903,.74,1.26,.798),(3.08,-2.456,.56,1.27,.89),(-4.448,-1.105,.764,1.289,.731),(2.788,-2.65,.56,1.28,1.117)]:
    front(x,y,z,w,h,'ivy')
def stream(rows):
    for a,b in zip(rows,rows[1:]):
        y,z,w,t=a;Y,Z,W,T=b
        face([(-w,y,z),(w,y,z),(W,Y,Z),(-W,Y,Z)],'flow',(0,-1,1),[(0,t),(1,t),(1,T),(0,T)])
stream([(-.21,1.734,.97,0),(-1.36,1.725,.946,.51),(-1.6,1.663,.955,.64),(-1.741,1.489,.918,.75),(-1.902,.962,.9,1.07),(-1.948,.699,.931,1.217),(-2.229,.69,1.174,1.37),(-2.524,.676,1.26,1.58),(-2.663,.578,1.247,1.65),(-2.815,.13,1.224,1.89),(-2.848,-.06,1.25,2)])
front(0,-1.997,.775,2.18,.329,'spray')
front(0,-2.868,.108,2.88,.332,'spray')
face([(-1.944,-3.921,.038),(1.944,-3.921,.038),(1.944,-2.259,.038),(-1.944,-2.259,.038)],'ripple',(0,0,1))

def material(name,path,metal):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    nodes=m.node_tree.nodes;links=m.node_tree.links
    bs=nodes.get('Principled BSDF')
    tex=nodes.new('ShaderNodeTexImage');tex.image=bpy.data.images.load(str(path))
    tex.image.alpha_mode='CHANNEL_PACKED';tex.interpolation='Closest';tex.location=(-790,100)
    links.new(tex.outputs['Color'],bs.inputs['Base Color'])
    def operation(name,f,value,x,y):
        a=nodes.new('ShaderNodeMath');a.operation=name;a.location=(x,y)
        links.new(f,a.inputs[0]);a.inputs[1].default_value=value
        return a.outputs[0]
    alpha=operation('GREATER_THAN',tex.outputs['Alpha'],.34,-241,-245)
    links.new(alpha,bs.inputs['Alpha'])
    if metal:
        mask=operation('LESS_THAN',tex.outputs['Alpha'],.75,-511,-69)
        links.new(operation('MULTIPLY',mask,.57,-212,154),bs.inputs['Metallic'])
        links.new(operation('MULTIPLY',tex.outputs['Alpha'],.84,-237,-51),bs.inputs['Roughness'])
    else:
        bs.inputs['Roughness'].default_value=.35
        links.new(tex.outputs['Color'],bs.inputs['Emission Color'])
        bs.inputs['Emission Strength'].default_value=.21
    tex.image.pack()
    return m
masonry=material('M_DH_Spillway',atlas,True)
water_mat=material('M_DH_SpringFlow',flow,False)
def export(name,pivot):
    mesh=bpy.data.meshes.new('SM_DH_'+name)
    mesh.from_pydata([v-Vector(pivot) for v in V],[],F)
    mesh.materials.append(masonry)
    if 1 in slots:mesh.materials.append(water_mat)
    mesh.update()
    for f,m in zip(mesh.polygons,slots):f.material_index=m
    uv=mesh.uv_layers.new(name='Atlas')
    assert len(U)==len(uv.data)
    for i,coord in enumerate(U):uv.data[i].uv=coord
    obj=bpy.data.objects.new(mesh.name,mesh)
    scene.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.remove_doubles(threshold=.00001)
    bpy.ops.mesh.quads_convert_to_tris(quad_method='BEAUTY',ngon_method='BEAUTY')
    bpy.ops.object.mode_set(mode='OBJECT')
    mesh.uv_layers.new(name='Lightmap',do_init=False)
    mesh.uv_layers.active_index=1
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(60),island_margin=.002)
    bpy.ops.object.mode_set(mode='OBJECT')
    mesh.uv_layers.active_index=0
    mesh.uv_layers[0].active_render=True
    bpy.context.view_layer.update()
    print('SPILLWAY',list(obj.dimensions),len(mesh.polygons),flush=True)
    bpy.ops.export_scene.fbx(filepath=str(out/(mesh.name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=True,add_leaf_bones=False)
    obj.location=pivot
    V.clear();U.clear();F.clear();slots.clear()
    return obj
obj=export('RoseSpillway',(0,0,0))
# Each moving piece has an independent spindle on the local Y axis.
disk(2.443,-1.338,2.12,.207,.808,'rim')
front(2.443,-1.761,2.12,2.188,2.188,'wheel')
front(2.443,-1.475,2.12,2.094,2.094,'wheel')
ring(2.443,-1.61,2.12,.953,.112,.271,32,'copper','band',0,tau)
disk(2.443,-1.834,2.12,.143,.184,'rim')
front(2.443,-1.931,2.12,.25,.25,'gear')

wheel=export('RoseWheel',(2.443,-1.61,2.12))
front(1.74,-1.337,2.39,1.522,1.522,'gear')
disk(1.74,-1.22,2.39,.107,.348,'copper')
pinion=export('RoseGear',(1.74,-1.337,2.39))
# Blender preview matches the local pitch rates on the Unreal actors.
for rotor,rate in [(wheel,12),(pinion,-18)]:
    rotor.parent=obj
    curve=rotor.driver_add('rotation_euler',1)
    curve.driver.expression='(frame-1)*'+str(math.radians(rate)/24)
scene.render.fps=24
scene.frame_start=1;scene.frame_end=1440
scene.frame_set(1)
# Preview only. The level supplies the actual water and sunlight.
def aim(o):o.rotation_euler=(Vector((-1.11,-.31,2.6))-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(4.2,-21,7.23))
cam=bpy.context.object
cam.data.type='ORTHO';cam.data.ortho_scale=14.2
aim(cam);scene.camera=cam
scene.world=bpy.data.worlds.new('Desert')
scene.world.color=(.31,.343,.43)
for loc,color,power,size in [((-4,-6,11),(1,.77,.51),1880,3),((3,5,10),(.61,.79,1),1220,4),((6,-4,3),(.68,.85,1),410,5)]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    l=bpy.context.object;l.data.color=color;l.data.size=size;l.data.energy=power;aim(l)
bpy.ops.mesh.primitive_plane_add(size=180)
pool=bpy.context.object
m=bpy.data.materials.new('Pool preview')
pool.data.materials.append(m)
m.use_nodes=True
nodes=m.node_tree.nodes
bs=nodes.get('Principled BSDF')
bs.inputs['Base Color'].default_value=(.016,.127,.154,1)
bs.inputs['Roughness'].default_value=.19
bs.inputs['Metallic'].default_value=.41
noise=nodes.new('ShaderNodeTexNoise');noise.inputs['Scale'].default_value=478
bump=nodes.new('ShaderNodeBump');bump.inputs['Strength'].default_value=.27;bump.inputs['Distance'].default_value=.072
m.node_tree.links.new(noise.outputs['Fac'],bump.inputs['Height'])
m.node_tree.links.new(bump.outputs[0],bs.inputs['Normal'])
scene.render.engine='CYCLES';scene.cycles.samples=8;scene.cycles.use_denoising=True
scene.render.resolution_x=1280;scene.render.resolution_y=800;scene.render.resolution_percentage=100
scene.render.filepath=str(out/'RoseSpillwayPreview.png')
bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(out/'RoseSpillway.blend'))
bpy.ops.render.render(write_still=True)

