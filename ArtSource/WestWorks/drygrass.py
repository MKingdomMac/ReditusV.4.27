"""Two original dry grass silhouettes at 64x64 each on cutout cards."""
from random import Random
from math import cos,sin
import numpy as np
from surfaces import png

def sheet(folder):
    art=np.zeros((64,128,3),dtype=np.uint8)
    for col in range(2):
        buf=np.zeros((64,64),dtype=np.uint8)
        rng=Random(734+col)
        def dot(x,y,v,w=1):
            if 0<=y<64 and 0<x<63:buf[y,x:x+w]=v
        # Paint from dark, distant blades toward the sunlit foreground stems.
        for depth in range(3):
            for i in range(12 if col else 10):
                x0=rng.randint(21,43)
                x1=rng.randint(4,59)
                h=rng.randint(20,48 if col else 37)+9-depth*6
                y0=58+rng.randrange(3)
                for j in range(h):
                    f=j/h
                    x=round(x0+(x1-x0)*(f*.35+f*f*.65))
                    y=y0-j
                    w=1+(j<h*.77)+(j<h*.44)
                    dot(x-1,y,1,w+1)
                    dot(x,y,min(7,2+depth+int(3*f)),w-1 if w>1 else 1)
                    if j>h*.44 and w>1:dot(x,y,6+int(depth>1))
                    if col and i%4==0 and j>h-10 and j%2:
                        dot(x-1,y,4,4)
                        dot(x-1+j%3,y,8,2)
        for i in range(56):
            x=rng.randint(9,53)
            y=rng.randint(54,60)
            if abs(x-32)<(61-y)*4+5:dot(x,y,rng.choice([1,1,2,3,4,5]),rng.randint(1,3))
        pal=['000000','251a26','43222a','58322a','785036','966840','bc884e','dfad64','f8d686']
        art[:,64*col:64*(col+1)]=np.array([list(bytes.fromhex(x)) for x in pal],dtype=np.uint8)[buf]
    png(folder/'T_WW_DryGrass.png',art)
    png(folder/'T_WW_DryGrass_Mask.png',np.repeat((art[:,:,:1]>0).astype('uint8')*255,3,axis=2))

def fan(poly,kind):
    # Deliberately offset the sheets. The two bases share the same patch of dirt.
    for x,y,rot,width,h,side in [(-.038,.024,-.38,.56,.40 if kind else .32,kind),
                               (.037,-.028,.85,.44,.36 if kind else .31,1-kind)]:
        pts=[]
        for u,v in [(0,0),(1,0),(1,1),(0,1)]:
            d=(u-.5)*width
            pts.append((x+d*cos(rot)+v*.045,y+d*sin(rot)+v*.047,v*h-h*.089))
        poly(pts,'tuft',[(.5*side+.003,.006),(.5*side+.497,.006),(.5*side+.497,.994),(.5*side+.003,.994)])
