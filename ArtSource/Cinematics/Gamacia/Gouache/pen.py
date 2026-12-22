"""Variable-width linework and pose charts for 'Still Air'."""
import re, math, os
from math import sin,cos,pi,exp,radians
from pathlib import Path
import numpy as np
import skia as sk
from functools import lru_cache
OUT=Path(os.environ.get('WASH_CACHE',Path(__file__).parent/'cache'))
OUT.mkdir(exist_ok=True,parents=True)
ROOT=Path(__file__).parent
INK='303044'
BR='614451'
def col(x):return int(('ff'+x) if len(x)==6 else x,16)
def paint(fill,width=0,opacity=1):
    p=sk.Paint(AntiAlias=True)
    if isinstance(fill,str):p.setColor(col(fill))
    else:p.setShader(fill)
    if width:
        p.setStyle(sk.Paint.kStroke_Style)
        p.setStrokeWidth(width)
        p.setStrokeJoin(sk.Paint.kRound_Join)
        p.setStrokeCap(sk.Paint.kRound_Cap)
    p.setAlphaf(opacity*p.getAlphaf())
    return p
def grad(x,y,x2,y2,*colors):return sk.GradientShader.MakeLinear([(x,y),(x2,y2)],[col(s) for s in colors])
def radial(x,y,r,*colors):return sk.GradientShader.MakeRadial((x,y),r,[col(s) for s in colors])
@lru_cache(5000)
def parse(s):
    return tuple(q if q.isalpha() else float(q) for q in re.findall(r'[MLQCZ]|-?\d*\.?\d+',s))
def ease(a,b,t):
    s=max(0,min(1,(t-a)/(b-a)))
    return s*s*(3-2*s)
def key(t,*pairs):
    return pairs[0][1]+sum((b[1]-a[1])*ease(a[0],b[0],t) for a,b in zip(pairs,pairs[1:]))
class Brush:
    def __init__(self,c,amount=0,project=None):
        self.c=c
        self.amt=amount
        self.project=project
    def move(self,x,y,angle=0,scale=1,ax=0,ay=0):
        self.c.save()
        self.c.translate(x,y)
        self.c.rotate(angle)
        self.c.scale(scale,scale)
        self.c.translate(-ax,-ay)
        return Brush(self.c)
    def pop(self):self.c.restore()
    def xy(self,x,y):
        if self.project:
            u,v=self.project(x,y)
            return x+self.amt*u,y+self.amt*v
        return x,y
    def path(self,s,alt=None):
        a=parse(s)
        if alt:
            b=parse(alt)
            assert len(a)==len(b),s
            a=[v if isinstance(v,str) else v+(b[i]-v)*self.amt for i,v in enumerate(a)]
        path=sk.Path();i=0
        while i<len(a):
            if isinstance(a[i],str):
                name=a[i];i+=1
                if name=='Z':path.close();continue
            n={'M':2,'L':2,'Q':4,'C':6}[name]
            v=a[i:i+n];i+=n
            if self.project and not alt:
                v=[e for j in range(0,n,2) for e in self.xy(*v[j:j+2])]
            if name=='M':path.moveTo(*v);name='L'
            elif name=='L':path.lineTo(*v)
            elif name=='Q':path.quadTo(*v)
            else:path.cubicTo(*v)
        return path
    def shape(self,fill,s,line=None,w=.85,a=1,alt=None):
        path=self.path(s,alt)
        if fill:self.c.drawPath(path,paint(fill,opacity=a))
        if line:self.c.drawPath(path,paint(line,w,a))
    def outline(self,fill,s,w=1,line=INK,alt=None):
        self.shape(fill,s,line,w,alt=alt)
    def line(self,color,w,s,a=1,alt=None):self.shape(None,s,color,w,a,alt)
    def mask(self,s,alt=None):
        self.c.save()
        self.c.clipPath(self.path(s,alt),doAntiAlias=True)
    def dot(self,color,x,y,r,v=None,a=1):
        x,y=self.xy(x,y);v=v or r
        self.c.drawOval(sk.Rect.MakeXYWH(x-r,y-v,r*2,v*2),paint(color,opacity=a))
    def shade(self,shader,a=1):
        self.c.drawPaint(paint(shader,opacity=a))
class Pose:
    def __init__(self,n):
        self.n=t=n
        k=lambda *p:key(t,*p)
        self.turn=k((0,.87),(11,.82),(17,.925),(26,.31),(34,-.045),(42,.02),(62,-.045),(66,-.045))
        self.pitch=k((0,7),(10,8.3),(17,11.5),(30,-9.8),(34,-10.8),(42,-7.2),(52,-8),(60,-6.8),(66,-6.6))
        self.facing=k((0,238),(16,241),(33,213),(43,214),(66,218))
        self.lift=k((0,143),(17,151),(31,109),(39,113),(49,111),(63,116),(66,116))
        self.scale=k((0,1.31),(14,1.33),(37,1.066),(65,1.105))
        self.gaze=k((0,-3.2),(5,-3.5),(8,2.3),(10,1.6),(21,2.6),(31,.7),(46,1.7),(55,2.8),(66,2.5))
        self.lid=k((0,.55),(5,.54),(9,.91),(13,.85),(17,0),(19,0),(23,.81),(28,.98),(37,.8),(48,.84),(56,.63),(66,.67))
        self.jaw=k((0,2),(10,3.5),(18,.2),(26,1.4),(33,2.5),(40,.2),(45,.4),(52,6.6),(56,5.1),(63,.12),(66,.2))
        self.breath=k((0,7),(13,4),(18,6),(33,-2),(40,0),(46,-3),(61,4),(66,4))
        self.drop=k((0,.06),(11,0),(19,-.025),(29,.5),(39,1.04),(46,.985),(65,1))
        self.hold=k((0,1),(14,.8),(23,1),(34,.12),(43,0),(66,0))
def front(x,y):
    # Near temple to tip of the muzzle
    u=min(1,max(0,(x-176)/122))
    return 4-u*57, 5.8*u
def ridge(x,y):
    t=min(1,max(0,(x-221)/84))
    return -15-t*21,2+4*t
def far(x,y):return -5-(320-x)*.17,2.4

