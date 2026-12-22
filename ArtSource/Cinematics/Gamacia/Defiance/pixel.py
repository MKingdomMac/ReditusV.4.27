"""Defiance. Original animated pixel drawings in a 480 x 270 field.
Each vertex can carry an individual foreshortening offset (dx, dy).
Shading is painted in indexed ramps with single-pixel cuts and cluster accents."""
from PIL import Image,ImageDraw
from math import sin,cos,pi,radians,sqrt,exp
import numpy as np
import os, random, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parent
OUT=Path(os.getenv('DEFIANCE_CACHE',ROOT/'Frames'))
OUT.mkdir(exist_ok=True,parents=True)
W,H=480,270
# Swatches from shadow to specular
palette=np.zeros((256,3),dtype='uint8')
def ramp(k,s):
    vals=np.array([list(bytes.fromhex(c)) for c in s.split()],dtype='uint8')
    palette[k:k+len(vals)]=vals
K=1
B,V,G,I,R,E,F=16,32,48,64,80,96,112
ramp(K,'080915 100e19 191328 231622 372031 483040')
ramp(B,'070f20 0c172d 11253f 173552 1a486e 1c5d89 2174a5 278fbd 45adcf 76cde0 a8ece7 e4fff4')
ramp(V,'1e1721 30212a 443036 574244 765853 997565 b29578 d2ba91 e4d4a6 f8e8bd fff3d2 fffbee')
ramp(G,'221222 3f1e25 62302a 82422a a75b2c c57630 dc9240 eeb053 fbd078 ffe598 fff0c2 fffff3')
ramp(I,'101023 1b192c 2e283d 443c50 58536a 707086 9290a1 b5b5bf cfd5d5 dce5de fff1cf fffffa')
ramp(R,'220f20 320e21 531327 741731 972434 b82f35 d64535 f3613a ff8650 ffa969 ffd48a fff7bb')
ramp(E,'111736 14285a 193a84 154bb4 1162bf 087ccb 029dd7 14c4ef 4ce2fb 8ffdfd d7ffff ffffff')
ramp(F,'271020 5d161a 96240d c3440b e9630b f38909 ffb018 ffca2f ffe56b fff396 fffff1 ffffff')
def base():return Image.new('L',(W,H),0)
def ease(a,b,t):
    q=min(1,max(0,(t-a)/(b-a)))
    return q*q*(3-2*q)
def keys(t,*p):
    for (u,a),(v,b) in zip(p,p[1:]):
        if t<=v:return a+(b-a)*ease(u,v,t)
    return p[-1][1]
def vec(x):
    if isinstance(x,tuple):return (*x,0,0)[:4]
    return x
def points(v):
    it=iter(v)
    return [vec(n) if isinstance(n,tuple) else (n,next(it),0,0) for n in it]
class Cel:
    def __init__(self,im,x=0,y=0,angle=0,z=1,turn=0,anchor=(0,0)):
        self.im=im
        self.d=ImageDraw.Draw(im)
        self.turn=turn
        self.a=z*cos(radians(angle));self.b=z*sin(radians(angle));self.z=z
        self.x=x-self.a*anchor[0]+self.b*anchor[1]
        self.y=y-self.b*anchor[0]-self.a*anchor[1]
    def xy(self,x,y,u=0,v=0):
        x+=self.turn*u;y+=self.turn*v
        return round(self.x+self.a*x-self.b*y),round(self.y+self.b*x+self.a*y)
    def path(self,v):return [self.xy(*pt) for pt in points(v)]
    def p(self,col,*v):self.d.polygon(self.path(v),fill=col)
    def o(self,col,*v,w=1,edge=K):
        pts=self.path(v)
        self.d.polygon(pts,fill=col)
        self.d.line(pts+[pts[0]],fill=edge,width=w,joint='curve')
    def l(self,col,*v,w=1):self.d.line(self.path(v),fill=col,width=w,joint='curve')
    def s(self,col,*v):
        for pt in self.path(v):self.d.point(pt,col)
    def oval(self,col,x,y,a,b):
        self.p(col,*[(x+a*cos(i*pi/16),y+b*sin(i*pi/16)) for i in range(32)])
    def slashes(self,col,x,y,n,step,dh,dx,dy):
        for j in range(n):
            self.l(col,x+j*step,y+j*dh,x+j*step+dx,y+j*dh+dy)
    def part(self,x,y,rot=0,z=1,turn=0):
        from math import atan2,degrees
        return Cel(self.im,*self.xy(x,y),degrees(atan2(self.b,self.a))+rot,self.z*z,turn)
    def tile(self,x,y,w,h,r,lit,dy=0):
        # Flaked scale. Shadowed overlap at bottom, broken light at top.
        self.p(r+lit-2,x,y+h*.38,x+w*.48,y,x+w,y+h*.39+dy,x+w*.65,y+h+dy,x+w*.19,y+h*.77)
        self.p(r+lit,x,y+h*.38,x+w*.46,y,x+w*.92,y+h*.36+dy,x+w*.56,y+h*.69+dy,x+w*.14,y+h*.62)
        self.l(r+min(11,lit+2),x+1,y+h*.34,x+w*.42,y)
def rim(c,x,y,r,col=G+11):
    c.l(col,x-r,y,x+r,y)
    c.l(col,x,y-r*.75,x,y+r*.75)
    c.p(col,x-3,y,x-1,y-1,x,y-4,x+1,y-1,x+3,y,x,y+3)
    c.s(col,x-2-r,y,x+r+3,y)
class Act:
    def __init__(self,n):
        # Expose drawings on twos. Lead the turn and the eyelids on ones.
        t=self.t=n if 15<=n<=31 or 42<=n<=48 else n-n%2
        a=self.k=lambda *p: keys(t,*p)
        self.turn=a((0,1),(9,.93),(14,1.04),(27,-.11),(34,.06),(44,-.02),(56,-.08),(66,-.09))
        self.pitch=a((0,5),(9,7),(15,11),(22,-2),(28,-13),(34,-8),(42,-6),(51,-9),(58,-10),(66,-8))
        self.X=a((0,226),(14,232),(26,211),(33,214),(41,213),(56,218),(66,217))
        self.Y=a((0,151),(12,157),(16,163),(25,112),(29,108),(36,114),(49,111),(57,114),(66,117))
        self.z=a((0,1.18),(16,1.22),(34,.96),(41,.98),(66,1.06))
        self.jaw=a((0,5),(8,6.5),(16,1),(20,1),(27,3.5),(33,1),(40,.4),(49,8.5),(53,7),(59,0),(66,0))
        self.blink=a((0,.46),(6,.68),(13,.54),(16,0),(18,0),(21,1.1),(28,.96),(35,.83),(42,.93),(48,.62),(55,.6),(66,.66))
        self.look=a((0,-4),(6,-4),(9,3),(14,2),(23,1),(34,2),(46,3),(66,3))
        self.shoulder=a((0,35),(14,42),(26,-3),(36,5),(46,-1),(54,0),(64,4))
        self.shield=a((0,.08),(12,0),(17,-.04),(32,.93),(36,1.03),(43,.94),(56,1),(66,1))
def headpose(im,a):
    return Cel(im,a.X,a.Y,a.pitch,a.z,a.turn,(239,103))

