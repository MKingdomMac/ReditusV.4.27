"""Blender background build. Metres, Y north. Uses the Rose Quarter's painted atlas."""
from pathlib import Path
import math, random, sys
from math import sin,cos,pi,tau
here=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(here.parent/'StatueTown'))
import Square as q
from Square import box,beam,drum,poly
q.output=here
r=random.Random(3430)
def course(x,y,z,width,depth,height,t,span=1.54):
    n=math.ceil(width/span)
    for i in range(n):
        box(x+width*((i+.5)/n-.5),y,z,width/n,depth,height,t)

def cable(a,b,drop,width,tex='iron',count=14):
    def at(f):
        return (a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f-4*drop*f*(1-f))
    for i in range(count):beam(at(i/count),at((i+1)/count),width,tex)
    return at

def paving():
    q.start()
    # A dusty entrance court with remnants of red pointing and a broken compass.
    for j in range(-9,4):
        for i in range(-10,10):
            x,y=(i+.5)*1.6,(j+.5)*1.6
            ink='pave' if j not in (-6,2) else 'redpave'
            if abs(i+.5)>5 and r.random()<.18:ink='stone'
            box(x,y,-.25,1.6,1.6,.5,ink,ang=(0,0,r.choice([0,180])))
    def ring(d,a,z=.014):return (d*cos(a),-1.65+d*sin(a),z)
    for i in range(48):
        a=i*tau/48
        b=a+tau/48
        def band(lo,hi,t):
            poly([ring(lo,a),ring(hi,a),ring(hi,b),ring(lo,b)],t)
        band(.53,.71,'redpave')
        band(3.53,3.72,'redpave')
        if i not in (1,2,27,28,29,41):
            band(3.72,3.86,'stone')
            band(3.86,3.95,'teal')
            if i%4==0:band(3.38,3.53,'brass')
        if i%4:continue
        # Different stone on the two halves of each narrow, pointed ray.
        tip=ring(3.39 if i%12==0 else 2.67,a)
        poly([ring(.71,a),tip,ring(1.22,a+.196)],'redpave')
        poly([ring(.71,a),ring(1.22,a-.196),tip],'stone')
    drum(0,-1.65,-.033,.532,.101,'iron','roseSign',N=28)
    for x in [-7.6,7.6]:
        for j in range(-8,3):
            box(x,1.6*j,.007,.27,1.592,.022,'teal')
            for side in [-1,1]:box(x+.185*side,1.6*j,.008,.075,1.593,.026,'redpave')
    # The low parapet is split open towards the distant sun.
    for side in [-1,1]:
        for k in range(9):
            x=side*(1.57+k*1.59)
            z=.23 if k==0 else (.42 if k in [1,5] else .72)
            box(x,5.02,z*.5-.05,1.59,.62,z+.1,'stone')
            box(x,5.02,z+.043,1.6,.689,.125,'ivory')
            if k in (0,3,6,8):
                h=z+.27
                box(x,5.01,h*.5,.56,.73,h,'brick')
                box(x,5.01,h-.097,.612,.77,.11,'iron')
                box(x,5.01,h+.023,.682,.796,.142,'stone')
                box(x,5.01,h+.097,.56,.687,.049,'copper')
        for i in range(30):
            x=side*r.uniform(1.3,12)
            y=r.uniform(4.12,4.69)
            a=r.uniform(.05,.32)
            box(x,y,.18*a,a,a*.8,a*.52,r.choice(['stone','ivory','brick']),ang=(r.randrange(-25,24),11,r.randrange(160)))
    q.finish('CourtPaving')

def lintel():
    q.start()
    # Side towers from an old tram terminus. Angled braces and fractured eaves
    # sit well beyond the combat lane at the back of the fighting area.
    for side in [-1,1]:
        h=7.48 if side<0 else 6.93
        for j in range(3):
            x=side*(9.34+j*2.63)
            y=3.35
            for k in range(5):
                box(x,y,.8+1.53*k,1.39,1.66,1.53,'brick')
                box(x,y-.86,.8+1.53*k,.86,.094,1.528,'plaster')
            for z,w,d,hz,tx in [(.5,2,2.16,.96,'stone'),(1,2.09,2.25,.16,'ivory'),
                                (1.23,1.76,1.89,.31,'teal'),(1.482,1.64,1.91,.19,'stone'),
                                (5.19,1.61,1.81,.2,'teal'),(5.41,1.79,2.05,.24,'stone'),
                                (5.64,2.13,2.22,.23,'ivory'),(5.85,2.27,2.31,.18,'iron')]:
                box(x,y,z,w,d,hz,tx)
            for dx in [-.59,.59]:box(x+dx,y-.888,3.37,.097,.18,3.62,'iron')
            box(x,y-.919,3.28,.79,.069,1.37,'teal','tracery')
            for k in (-1,1):beam((x+.57*k,y-.85,4.97),(x+1.42*k,y-.85,6.08),.185,'iron')
        course(side*12,3.4,6.29,8.15,2.34,.7,'stone')
        course(side*12,3.4,6.79,8.42,2.56,.32,'teal')
        course(side*12,3.4,7.025,8.68,2.66,.16,'copper')
        # Brass-arm standard with cloth hanging in folds and a torn hem.
        y=2.17
        x=side*7.5
        beam((x-side*1.04,y,h-.47),(x+side*2.3,y,h-.47),.105,'iron')
        beam((x+side*1.42,y,h-1.68),(x-side*.33,y,h-.47),.086,'copper')
        drum(x-side*1.1,y,h-.47,.135,.21,'brass',axis=0,N=8)
        for j in range(3):
            for i in range(12):
                def point(k,l):
                    f=k/12
                    drop=[0,.62,.87,1][l]
                    fringe=([0,.05,.29,.02,.16,.03,.1,.26,.05,.1,.01,.17,.22][k] if l==3 else 0)
                    return (x+(f-.5)*1.68+.16*side*drop,y-.09-.06*cos(f*tau*2)-.19*drop,h-.51-2.69*drop+fringe)
                t0,t1=[0,.62,.87,1][j:j+2]
                poly([point(i,j+1),point(i+1,j+1),point(i+1,j),point(i,j)],'rose',
                    [(i/12,t1),((i+1)/12,t1),((i+1)/12,t0),(i/12,t0)])
        # Rusted horizontal service pipes.
        for j in range(2):
            z=.38+j*.45
            drum(side*10.93,1.88,z,.19,6.58,'copper',axis=0)
            for k in range(5):drum(side*(7.66+k*1.29),1.88,z,.235,.126,'iron',axis=0)
            beam((side*7.7,1.88,z),(side*7.24,2.29,z-.28),.31,'iron')
        for i in range(2):
            x=side*(7.99+i*.53)
            beam((x,2.45,6.95),(x+.22,2.61,8.9+i*.62),.123,'iron')
    cable((-8.3,2.75,9.1),(8.4,2.98,9.86),2.38,.045)
    cable((-8.3,2.7,9.2),(8.4,2.86,9.4),2.05,.029)
    q.finish('CourtPortico')

def viaduct():
    q.start()
    # A broken riveted rail bridge recedes into the dust beyond the terrace.
    for k in range(8):
        x=k*4
        box(x+2,0,0,4.01,2,.41,'stone')
        for y in [-.97,.97]:
            for z in [-1.6,-.33]:
                box(x+2,y,z,4,.23,.26,'iron')
                box(x+2,y,z+.118,4,.29,.045,'copper')
            for u in (0,2):
                beam((x+u,y,-.36),(x+u+1,y,-1.6),.115,'iron')
                beam((x+u+1,y,-1.6),(x+u+2,y,-.36),.115,'iron')
                box(x+u,y,.61,.075,.088,.81,'iron')
            box(x+2,y,.985,4,.08,.1,'iron')
        if k%3==1:
            box(x,0,-2.11,3.94,2.72,.87,'brick')
            box(x,0,-2.64,3.48,2.4,.21,'stone')
            for i in range(6):box(x,0,-3.98-i*2.45,2.52,2.17,2.46,'stone')
            for side in [-1,1]:beam((x+1.13*side,-.92,-5.1),(x+4.64*side,-.92,-1.59),.32,'iron')
    for j in range(5):
        y=-1+j*.5
        beam((0,y,-.18),(-r.uniform(.3,2.66),y+.23,r.uniform(-1,.3)),.089,'iron')
    cable((0,-1,-1.59),(4,-1,-2.48),3.34,.056)
    q.finish('CourtViaduct')
for make in [paving,lintel,viaduct]:make()
