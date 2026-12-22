"""Build the breakable floor and grounded webs of Silk Hollow in Blender 5.2 (background).
Layout coordinates are metres, north up the page, positive X east.
"""
import bpy, sys, json, random, math
from math import pi, sin, cos
from pathlib import Path
from mathutils import Vector as V
here=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(here.parent/'StatueTown'))
import Square as kit
from Square import start,box,beam,hull,poly,front,drum
kit.output=here
rng=random.Random(7995)
rr=rng.uniform

# Each stone has a local pivot for Sequencer. A recessed seam follows its irregular perimeter.
edge=[-1.28,-.425,.425,1.28]
pts={(i,j):V((x+(rr(-.162,.162) if i in (1,2) else 0),
                y+(rr(-.155,.155) if j in (1,2) else 0),0))
     for i,x in enumerate(edge) for j,y in enumerate(edge)}
origins=[]
for j in range(3):
    for i in range(3):
        start()
        a=[pts[i,j],pts[i+1,j],pts[i+1,j+1],pts[i,j+1]]
        o=sum(a,V((0,0,0)))*.25
        origins.append([round(o.x*100,3),round(-o.y*100,3),0])
        ring=[]
        for k,p in enumerate(a):
            q=a[(k+1)%4]
            ring.append(p-o)
            # The opposing slab uses the same edge profile, in reverse.
            d=q-p
            w=V((-d.y,d.x,0)).normalized()*(1 if (d.x+d.y)>0 else -1)
            for f in [.31,.5,.69]:
                ring.append(p+d*f-o+w*(-.033 if f==.5 else .026))
        high=[p*.948+V((0,0,.035+rr(-.006,.006))) for p in ring]
        low=[p*.994+V((0,0,.002)) for p in ring]
        bot=[p*.853-V((0,0,rr(.23,.37))) for p in ring]
        for k,p in enumerate(high):
            n=(k+1)%len(ring)
            q=high[n]
            face=(p,q,V((0,0,.039)))
            poly(face,'sunbleached',[(.5+t.x*.6,.5-t.y*.6) for t in face])
            poly((low[k],low[n],q,p),'ash' if k%4 else 'beam')
            poly((bot[k],bot[n],low[n],low[k]),'ash')
            poly((bot[n],bot[k],(0,0,-.32)),'coal')
        for k in range(3):
            t=high[rng.randrange(16)]*.79
            box(t.x,t.y,.039,rr(.024,.12),rr(.029,.068),rr(.017,.041),'stone',ang=(4,2,rr(0,180)))
        tag='Silk_Slab%d'%(i+3*j)
        if '--rim-only' in sys.argv:
            kit.data[tag]=json.loads((here/'Breach.json').read_text())['meshes'][tag]
        else:
            kit.finish(tag)
start()
# A tapered shaft with inner faces, dark enough to read below the movable floor.
def mouth(r,z):
    return [V((x*r,y*r,z)) for x,y in [(-1,-1),(1,-1),(1,1),(-1,1)]]
top=mouth(1.284,.005);base=mouth(1.57,-3.5);end=mouth(1.4,-6.42)
for i in range(4):
    j=(i+1)%4
    poly((top[i],top[j],base[j],base[i]),'ash')
    poly((base[i],base[j],end[j],end[i]),'coal')
poly(end,'coal')
# Pin both victims to the ground. The tilted 48 x 72 sprites have their
# pivots at 44 cm. Each ankle sits 12 cm north of its pivot at z=4.3 cm.
snared=[(-2.66,1.63),(-.01,3.92)]

def thread(a,b,width=.03,dip=.02):
    a,b=V(a),V(b)
    m=(a+b)*.5-V((0,0,dip))
    beam(a,m,width,'ivory',width*.82)
    beam(m,b,width*.92,'lime',width*.72)

def shale(x,y,r,h,lean=0):
    # Irregular, buried shards give the outer silk lines a visible endpoint.
    a=rr(0,pi)
    points=[(cos(i*pi/3+a)*r*rr(.82,1.2),sin(i*pi/3+a)*r*.81) for i in range(6)]
    foot=[(x+dx,y+dy,-.067) for dx,dy in points]
    edge=[(x+lean*.54+dx*.9,y+dy*.93,h*rr(.42,.71)) for dx,dy in points]
    crown=[(x+lean+dx*.56,y+dy*.58,h*rr(.82,1.08)) for dx,dy in points]
    for j in range(6):
        k=(j+1)%6
        poly((foot[j],foot[k],edge[k],edge[j]),'ash')
        poly((edge[j],edge[k],crown[k],crown[j]),'sunbleached' if j%2 else 'stone')
        poly((crown[j],crown[k],(x+lean,y,h*1.04)),'sunbleached')
    return V((x+lean*.85,y,h*.82))

def snare(x,y,sign):
    # Three off-centre folds form a continuous skirt, sunk below the sand.
    # The top loop overlaps the sprite instead of leaving a strip of daylight.
    foot=V((x,y+.105,0))
    bands=[]
    for z,rx,ry,phase in [(-.052,.452,.339,0),(.055,.334,.251,.06),
                          (.135,.235,.181,.17),(.208,.163,.122,-.08)]:
        band=[]
        for j in range(12):
            a=j*pi/6+phase
            f=rr(.9,1.1)
            band.append(foot+V((rx*f*cos(a),ry*f*sin(a)-z*.24,z+rr(-.018,.018))))
        bands.append(band)
    for j in range(12):
        k=(j+1)%12
        for layer,(lo,hi) in enumerate(zip(bands,bands[1:])):
            tile=('ash','lime','ivory')[layer]
            poly((lo[j],lo[k],hi[k],hi[j]),tile)
        poly((bands[-1][j],bands[-1][k],foot+V((0,-.046,.205))),'ivory')
        if j%2==0:
            beam(bands[1][j],bands[2][k],.028,'ivory')
    # Fan the bindings down from the shins into the dirt. The ends pierce
    # the terrain, and a second run crosses the front of the ankle wraps.
    tips=[]
    for j in range(9):
        a=2*pi*j/9+sign*.17
        radial=V((cos(a),sin(a),0))
        tip=foot+radial*rr(.56,.94)
        tip.z=-.038
        shoulder=foot+radial*.135+V((0,-.062,rr(.175,.246)))
        knee=foot+radial*.345+V((0,0,.066))
        beam(shoulder,knee,.056,'ivory',.039)
        beam(knee,tip,.037,'ivory',.026)
        tips.append(knee.lerp(tip,.39))
        if j%3!=1:shale(tip.x,tip.y,rr(.067,.12),rr(.052,.113))
    for j in (0,2,3,5,6,7):
        thread(tips[j],tips[j+1],.024,.007)
    for s in (-1,1):
        thread((x-s*.145,y-.04,.247),(x+s*.29,y-.088,.1),.047,.013)

    # The upper silk is tensioned between rocks. No loose vertical spokes.
    high=shale(x-.57*sign,y+.42,.265,.986,-.103*sign)
    mid=shale(x+.561*sign,y+.342,.225,.648,.092*sign)
    low=shale(x-.862*sign,y+.223,.179,.32)
    small=shale(x+.82*sign,y+.108,.157,.224)
    hub=V((x,y+.145,.483))
    pegs=[low,high,mid,small,foot+V((.3*sign,.03,.056)),foot+V((-.29*sign,.06,.047))]
    for i,p in enumerate(pegs):
        thread(hub,p,.041,.019)
        q=pegs[(i+1)%len(pegs)]
        if i==4:continue
        thread(p,q,.034,.077 if i==1 else .029)
        for f in (.45,.734):
            thread(hub.lerp(p,f),hub.lerp(q,f),.018,.03)
    for s in [-1,1]:
        thread((x+s*.122,y+.018,.314),(x+s*.426,y+.27,.052),.051,.018)

    # A pair of low trails runs to the fixed lip, clear of the moving stone.
    end=V((-1.345,.923,.005) if sign==1 else (.238,1.377,.005))
    path=end-foot
    side=V((-path.y,path.x,0)).normalized()
    for s in [-1,1]:
        p=foot+side*s*.202+V((0,0,.08))
        q=foot+path*.56+side*s*.117+V((0,0,.025))
        beam(p,q,.037,'ivory',.024)
        beam(q,end+side*s*.044,.027,'lime',.022)
    for n in range(7):
        t=foot+path*rr(.26,.96)+side*rr(-.172,.172)
        shale(t.x,t.y,rr(.054,.105),rr(.033,.093))

for (x,y),sign in zip(snared,(1,-1)):
    snare(x,y,sign)
kit.finish('Silk_Rim')
(here/'Breach.json').write_text(json.dumps(dict(meshes=kit.data,offsets=origins,rediits=[[x*100,-y*100,44] for x,y in snared]),indent=1))
