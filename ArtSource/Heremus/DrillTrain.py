"""The auger train. Blender 5, background, factory startup. Outputs beside this script.
One 256px hand-defined pixel atlas. Units are metres, rail spacing 0.886 m.
"""
import bpy, math, random, struct, zlib
from pathlib import Path
from math import pi,tau,sin,cos,atan2,hypot
from mathutils import Vector
out=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
rng=random.Random(74)
def ramp(s):return [bytes.fromhex(c) for c in s.split()]
iron=ramp('100f1b 191828 252536 343446 484959 636577 898a94 bcb5ab f4dca9')
gold=ramp('1e1320 3b2025 60332a 894934 b96839 db934b efb968 f5d894 fff3cb')
teal=ramp('101324 172332 203845 255155 356d68 509082 82b19a b3d0ae f3dfab')
red=ramp('1b1120 391725 642332 933032 c84130 e76037 ff9660 ffc078 fff2b2')
black=iron[0]
canvas=[black]*(256*256)
tiles={}
def tile(name,x,y,w,h,c=black):
    global X,Y,W,H
    X,Y,W,H=tiles[name]=(x,y,w,h)
    assert x>=2 and x+w<=254 and y>=2 and y+h<=254
    rect(0,0,w,h,c)
def dot(x,y,c):
    x,y=round(x),round(y)
    if 0<=x<W and 0<=y<H:canvas[(Y+y)*256+X+x]=c
def rect(x,y,w,h,c):
    for j in range(y,y+h):
        for i in range(x,x+w):dot(i,j,c)
def stroke(x,y,u,v,c):
    n=max(1,round(abs(u-x)),round(abs(v-y)))
    for j in range(n+1):dot(x+(u-x)*j/n,y+(v-y)*j/n,c)
def circle(x,y,r,c,cut=0):
    for j in range(-r,r+1):
        for i in range(-r,r+1):
            if cut<=hypot(i,j)<=r+.25:dot(x+i,y+j,c)
def rivet(x,y,p=gold):
    x,y=round(x),round(y)
    rect(x-1,y-1,3,3,p[1]);rect(x-1,y-1,2,2,p[4]);dot(x-1,y-1,p[7])
def bevel(x,y,w,h,p,n=4):
    rect(x,y,w,h,p[0]);rect(x+1,y+1,w-2,h-2,p[n-2]);rect(x+1,y+1,w-3,h-3,p[n+1])
    rect(x+2,y+2,w-5,h-5,p[n])
def pipe(points,p=gold):
    for d,k in [(3,0),(2,1),(1,3),(0,6),(-1,2)]:
        for (x,y),(u,v) in zip(points,points[1:]):
            stroke(x+d,y+d,u+d,v+d,p[k])
def patina(n,p=gold):
    for _ in range(n):
        x=rng.randrange(W);y=rng.randrange(H)
        rect(x,y,rng.choice((1,2,2,3)),1,p[rng.choice((1,2,3))])
        if rng.random()<.28:dot(x,y-1,p[5])
def panel():
    for y in range(H):
        for x in range(W):
            d=min(x,W-1-x)
            dot(x,y,teal[2+(y<H*.76)+(x<W*.45)-(d<2)])
    patina(44)
    for x in [1,W-4]:
        rect(x,0,3,H,iron[1]);rect(x,0,1,H,gold[4])
        for y in range(3,H,8):rivet(x+1,y)
    for y in [1,35,H-5]:
        rect(0,y,W,4,iron[1]);rect(0,y,W,1,gold[6]);rect(0,y+1,W,1,gold[3])
def window(x,y,w,h):
    for j in range(h):
        for i in range(w):
            d=min(i,w-1-i,h-1-j,w*.5-hypot(i-w*.5,min(0,j-8)))
            k=1+(i<.6*w)+(j<h*.6)+((i+j*.62)%17<4)
            col=iron[k] if i+j*.62>w*.58 else teal[k]
            if d<3:col=[black,gold[5 if i<w*.5 else 3],iron[0]][max(0,int(d))]
            if d>=0:dot(x+i,y+j,col)
    for dx in (w//2,):
        rect(x+dx-1,y+2,3,h-2,iron[1]);rect(x+dx-1,y+3,1,h-5,gold[4])
    rect(x+1,y+9,w-2,2,iron[0]);rect(x+1,y+9,w-2,1,gold[4])
    rect(x-1,y+h,w+2,2,iron[0]);rect(x-1,y+h,w+2,1,gold[6])
# Cylindrical UVs. Light bands painted around the boiler read even in shade.
tile('boiler',2,2,120,72)
for y in range(H):
    k=next(k for limit,k in [(4,4),(11,5),(15,6),(17,7),(20,6),(27,5),(38,4),(46,3),(55,2),(60,3),(66,2),(72,1)] if y<limit)
    for x in range(W):
        scuff=1 if (x+3*y)%57<3 and y in (12,14,18,19) else 0
        dot(x,y,iron[max(1,k+scuff-(x<5 or x>109)-(x>96 and y>21))])
for _ in range(83):
    x=rng.randrange(118);y=rng.randrange(68)
    if y>36:rect(x,y,rng.randrange(1,5),1,iron[rng.choice((1,2,3,4))])
    if y<20:rect(x,y,rng.randrange(1,7),1,iron[rng.choice((4,5,6))])
for x in [4,23,52,81,109]:
    for y in range(72):
        m=2 if 9<=y<=19 else (1 if y<=33 or 53<=y<59 else 0)
        for i,k in enumerate((0,1,5,3,4,3,1,0)):
            dot(x+i,y,gold[k+m] if k else iron[1])
    for y in range(6,71,10):rivet(x+4,y)
pipe([(3,39),(61,39),(70,29),(107,29),(115,21)])
pipe([(42,68),(42,54),(48,48),(99,48),(110,59),(119,59)],iron)
for x in [13,31,58,80,102]:
    y=39 if x<65 else 29
    bevel(x,y-3,6,9,gold)
for r,k in [(9,0),(8,3),(7,6),(6,2),(5,0)]:circle(32,40,r,red[k])
for a in range(0,6):
    stroke(32,40,32+6*cos(a*pi/3),40+6*sin(a*pi/3),red[5])
rivet(32,40)
for j in range(7):rect(64+j*4,54,2,8,iron[1]);rect(65+j*4,54,1,8,iron[4])
tile('cab',126,2,58,58)
panel();window(9,3,40,29)
for i in [8,31]:
    bevel(i,40,19,12,teal,3)
    for x in (i+3,i+15):rivet(x,44)
bevel(3,16,9,15,gold);rect(5,19,5,8,gold[6]);rect(6,20,2,6,gold[8])
tile('end',188,2,64,58)
panel();window(6,4,24,27);window(34,4,24,27)
bevel(6,40,52,12,iron)
for j in range(4):rect(10,42+j*2,43,1,iron[1])
for x in (8,54):rivet(x,45)
# Tapering screw flights painted into the UV wrap.
tile('auger',2,78,64,92)
for j in range(H):
    a=j/H*tau
    s=sin(a+.4)
    for i in range(W):
        phase=(i/64*3.7-j/H)%1
        k=next(k for f,k in ((.11,0),(.18,2),(.23,5),(.31,8),(.36,6),(.47,3),(.53,1),(.64,2),(.87,4),(1,3)) if phase<f)
        light=round(1.25*s)+int(.55<s<.83)
        q=max(0,min(8,k+light-(i>57)))
        dot(i,j,(gold if .18<=phase<.23 or .36<=phase<.47 else iron)[q])
# Wheel face, dished rims, recessed spokes and counterweight.
tile('wheel',70,78,44,44)
for y in range(H):
    for x in range(W):
        a,b=x-21.5,y-21.5
        r=hypot(a,b); t=atan2(b,a)
        l=round(-1.7*sin(t+.4))
        p=iron;k=0
        if r>21:k=3+l
        elif r>20:k=6+l
        elif r>18:k=3+l;p=gold
        elif r>16:k=4+l
        elif r>15:k=1
        elif r<6:k=4+l;p=gold
        elif abs(sin(t*6)*r)<5:k=4+l//2
        elif abs(sin(t*6+.38)*r)<9:k=2
        dot(x,y,p[max(0,min(8,k))])
circle(22,22,4,iron[1]);circle(22,22,3,gold[4]);rect(20,20,3,2,gold[7])
for i in range(8):rivet(22+18*cos(i*pi/4),22+18*sin(i*pi/4),iron)
tile('collar',70,126,44,44)
for y in range(44):
    for x in range(44):
        a,b=x-21.5,y-21.5
        r=hypot(a,b);l=round(-1.7*sin(atan2(b,a)+.6))
        k=next(k for m,k in [(14,1),(15,6),(16,1),(20,4),(21,6),(22,2),(38,0)] if r<m)
        dot(x,y,gold[max(0,min(8,k+l))])
for j in range(12):rivet(21.5+18*cos(j*pi/6),21.5+18*sin(j*pi/6),iron)
tile('roof',118,78,70,76,iron[3])
for x in range(70):
    m=4+(x in range(10,28))-(x>42)-(x>55)
    rect(x,0,1,76,iron[m])
patina(104,iron)
for i in range(2,70,8):
    rect(i,0,2,H,iron[1]);rect(i-1,0,1,H,iron[6 if i<35 else 4])
for y in (1,35,70):
    rect(0,y,W,5,gold[1]);rect(0,y+1,W,2,gold[4]);rect(0,y+1,W,1,gold[6])
    for i in range(6,70,8):rivet(i,y+2)
tile('cradle',192,78,60,76,iron[2])
bevel(0,0,W,H,iron)
patina(58)
for i in range(4,60,7):
    rivet(i,5);rivet(i,71)
    rect(i,56,4,12,black);rect(i,56,1,12,gold[4])
for y in range(9,55,6):rivet(4,y);rivet(55,y)
tile('ledge',118,158,134,12,iron[3])
for j,k in enumerate((7,4,2,1,3,4,4,3,2,1,3,0)):rect(0,j,W,1,(gold if j<4 else iron)[k])
for i in range(4,W,9):rivet(i,6)
tile('stack',2,174,84,36)
for x in range(W):
    s=cos(tau*x/W*2+.7)
    for y in range(H):
        k=next(k for m,k in [(2,6),(4,4),(5,2),(8,4),(10,1),(11,5),(26,3),(27,6),(29,3),(31,2),(32,6),(40,4)] if y<m)
        dot(x,y,(iron if 10<y<26 else gold)[min(8,max(0,k+round(1.55*s)))])
for x in range(4,84,8):rivet(x,6,iron);rivet(x,33,iron)
tile('rim',90,174,84,36)
for y in range(H):
    rect(0,y,W,1,iron[4+int(y<11)-int(y>22)-int(y>31)])
for j in range(0,84,7):rect(j,0,1,H,iron[2])
tile('frame',178,174,74,36,iron[2])
for y in (0,15,31):bevel(0,y,W,5,gold)
for x in range(3,W,10):
    rivet(x,8,iron);rivet(x,24,iron)
    rect(x+3,19,3,12,iron[0])
tile('rod',2,214,132,12)
for j,k in enumerate([1,4,6,5,3,2,3,4,3,2,1,0]):rect(0,j,W,1,iron[k])
for x in [6,46,86,126]:
    circle(x,6,5,gold[2]);circle(x,6,4,gold[5]);circle(x,6,3,iron[2]);rivet(x,5)
for i,(name,p) in enumerate([('dark',iron),('band',gold),('paint',teal),('oxide',red)]):
    tile(name,2+63*i,230,59,23,p[3])
    patina(18,p)
    for y,k in [(0,1),(1,6),(2,5),(18,2),(20,4),(21,1),(22,0)]:rect(0,y,W,1,p[k])
    for x in range(5,59,12):rivet(x,5,p)
tile('opening',138,214,26,12,iron[0])
tile('rail',168,214,84,12)
for i,k in enumerate((1,2,5,7,6,4,3,2,4,3,1,0)):rect(0,i,W,1,gold[k])
# Wreck pass. Pixel-scale holes and edge wear follow seams and fasteners.
rust=ramp('140f19 281821 432329 62302a 83402d a45634 bf7441 d99554 edb679')
silk=ramp('201825 38303b 56505a 776e69 9d9180 bcb599 d7d1b0 e8dec6 fff6dc')
def use(name):
    global X,Y,W,H
    X,Y,W,H=tiles[name]
def polyfill(points,c):
    for y in range(max(0,min(v for u,v in points)),min(H,max(v for u,v in points)+1)):
        cut=sorted(round(x+(y-v)*(u-x)/(w-v)) for (x,v),(u,w) in zip(points,points[1:]+points[:1]) if min(v,w)<=y<max(v,w))
        for a,b in zip(cut[::2],cut[1::2]):rect(a,y,b-a+1,1,c)
def stain(x,y,rx,ry,p=rust,level=4):
    for j in range(-ry,ry+1):
        for i in range(-rx,rx+1):
            d=(i/rx)**2+(j/ry)**2+.23*sin(i*1.14+j*.71)+.18*cos(j*1.91-i*.53)+rng.uniform(-.13,.13)
            if d<1:
                k=level-(d>.42)-(d>.82)+rng.choice([0,0,0,0,1,-1])
                if .73<d<1 and j>0 and rng.random()<.34:k=level+2
                dot(x+i,y+j,p[max(0,min(8,k))])
def drip(x,y,n):
    for i in range(n):
        dot(x,y+i,rust[2 if i<n*.72 else 3])
        if i<n*.48:dot(x+1,y+i,rust[4])
def split(pts):
    for (x,y),(u,v) in zip(pts,pts[1:]):
        stroke(x,y+1,u,v+1,iron[5]);stroke(x,y,u,v,black)
def breach(points):
    polyfill([(x,y+2) for x,y in points],rust[5])
    polyfill([(x,y+1) for x,y in points],iron[3])
    polyfill(points,black)
def web(x,y,sx,sy,w,h):
    # Five taut spokes with uneven scalloped catch threads.
    rays=[(1,0),(.91,.34),(.71,.69),(.38,.94),(0,1)]
    def node(i,r):
        a,b=rays[i]
        return round(x+sx*w*r*a),round(y+sy*h*r*b)
    for i in range(5):
        a,b=node(i,1)
        stroke(x,y,a,b,silk[4 if i in (1,3) else 3])
    for j,r in enumerate([.36,.67,.96]):
        for i in range(4):
            if i==2 and j==2:continue
            a,b=node(i,r);u,v=node(i+1,r)
            m,n=round(x+.42*(a+u-2*x)),round(y+.42*(b+v-2*y))
            stroke(a,b,m,n,silk[4]);stroke(m,n,u,v,silk[3 if j==1 else 5])
            dot(a,b,silk[6])
    a,b=node(2,.96)
    stroke(a,b,a,b+sy*3,silk[3]);dot(a,b+sy*4,silk[6])
for name in ('boiler','wheel','collar','ledge','frame','cab','end','roof','cradle','dark','band','stack','rim','rail','rod','oxide','auger'):
    use(name)
    for j in range(H):
        for i in range(W):
            r,g,b=canvas[(j+Y)*256+X+i]
            # Soot and dull oxidised brass, strongest around loose joints.
            shade=.82 if r>g+15 else .93
            if name in ('rim','frame','rod','stack','band','roof'):shade*=.86
            dot(i,j,bytes((int(r*shade),int(g*shade*.94),int(b*shade*.95))))
    for j in range(max(2,(W*H)//264)):
        a=rng.randrange(W); b=rng.choice([rng.randrange(H),H-2,2])
        stain(a,b,rng.randrange(2,7),rng.randrange(1,4),rust,rng.choice([3,4,4,5]))
        if j%3==1:drip(a,b,rng.randrange(3,13))
use('boiler')
for x,y,r,h in [(6,14,14,9),(48,5,13,7),(79,45,9,7),(96,24,12,5),(55,64,23,8),(109,52,14,7)]:
    stain(x,y,r,h,rust,4)
    for k in range(4):drip(x+rng.randint(-r,r),y,rng.randrange(6,18))
# Split in the jacket exposes the charcoal-black inner shell.
stain(61,22,17,12,iron,2)
breach([(44,29),(54,22),(51,18),(60,19),(70,10),(68,17),(74,17),(65,22),(67,25),(58,24),(54,29),(52,26)])
for pts in [[(70,13),(78,9),(76,6),(86,2)],[(51,25),(47,33),(44,32),(40,38)],[(65,22),(73,26),(80,23)]]:split(pts)
stroke(54,20,59,20,rust[6]);stroke(64,18,69,13,iron[6])
use('roof')
for x,y,r,h in [(13,2,14,12),(47,35,17,10),(66,55,7,21),(28,74,13,10),(59,9,8,12)]:
    stain(x,y,r,h,rust,4)
breach([(40,20),(46,26),(48,21),(52,28),(59,24),(58,35),(67,38),(52,42),(49,54),(45,44),(40,48),(43,37),(36,37),(44,33)])
for i in [46,55]:rect(i,30,2,12,iron[2])
use('cab')
stain(51,44,10,14);stain(12,52,13,7)
breach([(28,39),(39,41),(47,35),(44,42),(56,46),(49,48),(52,56),(40,54),(42,50),(33,49),(37,46)])
stroke(39,42,47,36,rust[6]);drip(24,34,17)
# Brown frames, splintered mullion, shards of blue glass and corner webs.
rect(10,8,39,24,rust[2])
for i in [11,28,46]:
    rect(i,7,3,25,rust[3]);rect(i,8,1,23,gold[5])
rect(8,31,42,3,rust[3]);rect(9,31,39,1,gold[6])
for x in [14,31]:
    rect(x,7,15,23,black)
    polyfill([(x,7),(x+14,7),(x+14,11),(x+9,10),(x+8,16),(x+6,11),(x+2,14)],iron[3])
    polyfill([(x,30),(x,21),(x+4,26),(x+7,23),(x+5,29),(x+12,26),(x+14,17),(x+14,30)],teal[2])
    stroke(x,21,x+4,26,iron[5]); stroke(x+12,26,x+14,19,iron[4])
rect(10,14,21,2,rust[4]);rect(44,14,4,2,rust[5])
web(12,7,1,1,19,18);web(46,30,-1,-1,13,12)
use('end')
for x in [8,36]:
    rect(x,9,20,21,rust[3]);rect(x+1,9,18,20,black)
    rect(x+9,7,2,21,rust[4]);rect(x,14,20,2,rust[3])
    stroke(x+3,26,x+1,20,iron[4]);stroke(x+18,22,x+14,28,teal[4])
web(9,9,1,1,15,15);web(55,9,-1,1,16,17)
stain(25,47,20,6)
use('auger')
for x,y in [(6,12),(41,47),(17,69),(32,88)]:stain(x,y,6,6,rust,4)
split([(9,0),(14,11),(9,14),(14,19),(11,25)])
use('wheel');stain(33,33,12,6);stain(8,27,5,6)
use('cradle');stain(12,66,12,9);stain(43,38,9,15)
tile('snapped',202,64,35,10,iron[1])
for i in range(35):
    for j in range(10):
        d=hypot((i-17)*.29,j-4.5)+rng.uniform(-.4,.4)
        dot(i,j,black if d<2.4 else rust[3] if d<3.1 else iron[5 if j<4 else 3] if d<4.1 else rust[4])

# Two pixels of bleed guard each island on the smaller mip levels.
for x,y,w,h in tiles.values():
    for j in range(-2,h+2):
        for i in range(-2,w+2):
            canvas[(y+j)*256+x+i]=canvas[(y+min(h-1,max(0,j)))*256+x+min(w-1,max(i,0))]
def chunk(k,data):
    return struct.pack('>I',len(data))+k+data+struct.pack('>I',zlib.crc32(k+data))
pixels=b''.join(b'\0'+b''.join(canvas[i:i+256]) for i in range(0,len(canvas),256))
art=out/'T_DrillTrain.png'
art.write_bytes(bytes.fromhex('89504e470d0a1a0a')+chunk(b'IHDR',struct.pack('>IIBBBBB',256,256,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(pixels,9))+chunk(b'IEND',b''))
# Each part maps onto a painted face or a continuous strip.
V,F,U=[],[],[]
def face(q,t,normal,uv=None):
    coords=[(0,1),(1,1),(1,0),(0,0)] if uv is None else uv
    assert len(q)==len(coords)
    q=list(map(Vector,q))
    if (q[1]-q[0]).cross(q[2]-q[0]).dot(Vector(normal))<0:q=q[::-1];coords=coords[::-1]
    X,Y,W,H=tiles[t]
    F.append(list(range(len(V),len(V)+len(q))))
    V.extend(q)
    U.extend([((X+.5+u*(W-1))/256,1-(Y+.5+v*(H-1))/256) for u,v in coords])
def box(x,y,z,w,l,h,side='dark',end=None,top=None):
    a,b=x-w/2,x+w/2;c,d=y-l/2,y+l/2;e,f=z-h/2,z+h/2
    for s in [-1,1]:
        i,j,k=(a,c,e) if s<0 else (b,d,f)
        face([(i,c,e),(i,d,e),(i,d,f),(i,c,f)],side,(s,0,0))
        face([(a,j,e),(b,j,e),(b,j,f),(a,j,f)],end or side,(0,s,0))
        face([(a,c,k),(b,c,k),(b,d,k),(a,d,k)],top or 'dark',(0,0,s))
def drum(axis,center,r,h,t,end,n=12,r2=None):
    # +Y cylinders start at the drill tip, +Z at stack foot.
    def p(i,j):
        a=tau*i/n
        radius=r if not j or r2 is None else r2
        co=radius*sin(a);si=radius*cos(a);d=(j-.5)*h
        return Vector(center)+Vector([(d,co,si),(co,d,si),(co,si,d)][axis])
    for i in range(n):
        q=[p(i,0),p(i+1,0),p(i+1,1),p(i,1)]
        norm=(q[0]+q[1]+q[2]+q[3])/4-Vector(center);norm[axis]=0
        a,b=i/n,(i+1)/n
        uv=[(a,1),(b,1),(b,0),(a,0)]
        if t in ('boiler','auger'):
            v=lambda t:1-abs(t*2-1)
            l,u=(v(a),v(b)) if t=='boiler' else (a,b)
            uv=[(0,l),(0,u),(1,u),(1,l)] if t=='boiler' else [(1,l),(1,u),(0,u),(0,l)]
        face(q,t,norm,uv)
    for j in [0,1]:
        if axis==2 and end==('dark','opening') and j:continue
        normal=[0,0,0];normal[axis]=2*j-1
        face([p(i,j) for i in range(n)],end[j] if isinstance(end,tuple) else end,normal,
            [(.5+.5*sin(tau*i/n),.5-.5*cos(tau*i/n)) for i in range(n)])
# Closed, simple solids keep the shadow volume legible.
box(0,.685,.587,.698,4.297,.566,'frame')
box(0,.654,.959,1.483,4.48,.162,'ledge','band')
box(0,2.844,.69,1.531,.144,.34,'dark','frame')
box(0,2.993,.723,.21,.224,.152,'dark','band')
for s in [-1,1]:
    for y in (-.583,.427,1.437,2.447):
        drum(0,(s*.443,y,.454),.454,.177,'rim','wheel',16)
    if s<0:box(s*.562,.931,.377,.083,3.33,.213,'rod','dark')
    else:
        # The snapped rod drops away from the second wheel.
        start=len(V)
        box(.562,-.05,.377,.083,1.368,.19,'rod','dark')
        for v in V[start:]:v.z-=(v.y+.734)*.17
        box(.562,1.741,.377,.083,1.71,.19,'rod','dark')
    drum(1,(s*.581,-1.171,.578),.194,.553,'dark','collar')
    box(s*.751,2.17,.723,.164,1.004,.30,'frame')
drum(1,(0,.067,1.619),.602,3.018,'boiler','collar',16)
box(0,2.183,1.704,1.436,1.39,1.40,'cab','end','paint')
# Six facets make the barrel roof. Its ribs are painted.
def roof(i,j,lo=False):
    a=(i/6-.5)*1.39
    bend=([0,0,.02,.01,-.15,.18,-.081] if j else [0,-.05,-.07,0,.105,-.25,.195])[i]
    tear=([0,0,0,0,-.06,-.28,0] if j else [0,0,0,0,.04,.52,.32])[i]
    return (1.261*sin(a),1.332+1.67*j+tear,1.431+1.261*cos(a)-.088*lo+bend)
for i in range(6):
    for k in [0,1]:
        face([roof(i,0,k),roof(i+1,0,k),roof(i+1,1,k),roof(i,1,k)],'roof' if not k else 'dark',(0,0,1-2*k),
             [(i/6,0),((i+1)/6,0),((i+1)/6,1),(i/6,1)])
    for j in (0,1):
        face([roof(i,j,True),roof(i+1,j,True),roof(i+1,j),roof(i,j)],'rail',(0,j*2-1,0))
for j in [0,1]:
    for i in [0,6]:
        if j==0:face([roof(i,0,True),roof(i,1,True),roof(i,1),roof(i,0)],'rail',(i-3,0,0))
    face([roof(i,j,True) for i in range(7)],'paint',(0,j*2-1,0),[(i/6,1-4*(roof(i,j,True)[2]-roof(0,j,True)[2])) for i in range(7)])
stackStart=len(V)
drum(2,(0,-.654,2.473),.222,.677,'stack','dark',12,.272)
drum(2,(0,-.654,2.802),.265,.178,'band',('dark','opening'),12,.335)
# Open stack. The inset mouth stays dark from an elevated camera.
def throat(j,r,z):return (.0+r*sin(tau*j/12),-.654+r*cos(tau*j/12),z)
for i in range(12):
    face([throat(i,.335,2.891),throat(i+1,.335,2.891),throat(i+1,.249,2.891),throat(i,.249,2.891)],'rail',(0,0,1))
    face([throat(i,.249,2.891),throat(i+1,.249,2.891),throat(i+1,.212,2.72),throat(i,.212,2.72)],'opening',(-sin(i*tau/12),-cos(i*tau/12),0))
face([throat(i,.212,2.72) for i in range(12)],'opening',(0,0,1),[(.5+.45*cos(tau*i/12),.5+.45*sin(tau*i/12)) for i in range(12)])
# The dented stack leans towards the missing drill. Leave the high lip intact.
for v in V[stackStart:]:
    f=max(0,(v.z-2.178)/.713)
    a=round(atan2(v.x,v.y+.654)*12/tau)%12
    if v.z>2.89:
        v.z-=[0,.04,.023,.122,.09,.145,.026,.066,.03,.017,.015,.01][a]
    v.x+=.244*f
    v.y-=.136*f
for y,r in ((.107,.22),(.845,.19)):
    drum(2,(0,y,2.331),r,.354,'stack','collar',10,r*.75)
# Front shield and rail guard.
box(0,-1.45,.828,1.748,.285,1.122,'oxide','cradle')
box(0,-1.427,1.656,1.022,.308,.571,'band','cradle')
box(0,-1.727,.207,1.832,.528,.252,'band','cradle','frame')
for x,z,r,length in [(0,1.673,.48,1.461),(-.433,.773,.393,1.158),(.433,.773,.393,1.158)]:
    drum(1,(x,-1.741,z),r*1.08,.337,'stack','collar',16)
    if x<=0:
        drum(1,(x,-1.896-length/2,z),.017,length,'auger',('dark','opening'),16,r*.809)
    else:
        start=len(V)
        drum(1,(x,-2.188,z),.18,.584,'auger',('snapped','opening'),16,r*.809)
        for v in V[start:]:
            if v.y<-2.42:
                a=round(atan2(v.x-x,v.z-z)*16/tau)%16
                v.y+=[.04,-.09,-.03,.042,-.04,.102,-.01,.046][a%8]
                v.x+=.087
                v.z-=.153
mat=bpy.data.materials.new('M_DrillTrain')
mat.use_nodes=True
nodes=mat.node_tree.nodes
t=nodes.new('ShaderNodeTexImage')
t.image=bpy.data.images.load(str(art));t.image.pack()
t.interpolation='Closest';t.location=(-390,100)
p=nodes.get('Principled BSDF')
mat.node_tree.links.new(t.outputs[0],p.inputs['Base Color'])
p.inputs['Metallic'].default_value=.14
p.inputs['Roughness'].default_value=.79
p.inputs['Specular IOR Level'].default_value=.12
mesh=bpy.data.meshes.new('SM_BanditDrillTrain')
mesh.from_pydata(V,[],F)
mesh.materials.append(mat)
mesh.update()
uv=mesh.uv_layers.new(name='Atlas')
assert len(U)==len(uv.data)
for i,coord in enumerate(U):uv.data[i].uv=coord
obj=bpy.data.objects.new(mesh.name,mesh)
scene.collection.objects.link(obj)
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
bpy.ops.uv.smart_project(angle_limit=math.radians(66),island_margin=.0012)
bpy.ops.object.mode_set(mode='OBJECT')
mesh.uv_layers.active_index=0
mesh.uv_layers[0].active_render=True
bpy.context.view_layer.update()
print('TRAIN',list(obj.dimensions),len(mesh.polygons),flush=True)
bpy.ops.export_scene.fbx(filepath=str(out/(mesh.name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=True,add_leaf_bones=False)
def aim(o):o.rotation_euler=(Vector((0,0,1.26))-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(7.2,-7.07,4.21))
cam=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=7.25
aim(cam)
scene.camera=cam
scene.world=bpy.data.worlds.new('Night')
scene.world.color=(.065,.071,.104)
for loc,color,power in [((2,-4,6),(1,.79,.56),570),((4,4,4),(.54,.74,1),440),((-4,2,5),(1,.61,.33),650)]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    l=bpy.context.object
    l.data.color=color
    l.data.size=4
    l.data.energy=power
    aim(l)
bpy.ops.mesh.primitive_plane_add(size=120,location=(0,0,-.036))
floor=bpy.context.object
dark=bpy.data.materials.new('Backdrop')
dark.use_nodes=True
dark.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.031,.026,.044,1)
floor.data.materials.append(dark)
scene.render.engine='CYCLES'
scene.cycles.samples=4
scene.cycles.use_denoising=True
scene.render.resolution_x=1000
scene.render.resolution_y=620
scene.render.resolution_percentage=100
scene.render.filepath=str(out/'DrillTrain.png')
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.context.view_layer.objects.active=obj
bpy.ops.wm.save_as_mainfile(filepath=str(out/'BanditDrillTrain.blend'))
bpy.ops.render.render(write_still=True)

