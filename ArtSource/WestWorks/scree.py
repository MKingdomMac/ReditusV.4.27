"""Western scree and dead scrub. Standalone UV islands share one original 256 px sheet."""
from math import sin,cos,pi
from random import Random
import numpy as np
from surfaces import png

def atlas(folder):
    out=np.zeros((256,256,3),dtype=np.uint8)
    for i,swatch in enumerate([
      '27202a 413039 574042 79513f 936749 b07f58 d2a06a f0c885',
      '211d26 302933 47343c 594549 785b53 96735e b79172 e4bb88',
      '1c1c27 292631 36313e 4b424b 625257 876957 a98768 d6b386',
      '241f25 3b2c30 583936 784c38 a66b40 c3874d dda963 ffd796']):
        pal=np.array([list(bytes.fromhex(s)) for s in swatch.split()],dtype=np.uint8)
        for j in range(4):
            rng=Random(463+i*37+j*91)
            y,x=np.indices((60,60))
            shade=(np.full((60,60),[4,3,5,2][j]) + (y<7) - (y>45) - (y>55)).astype(int)
            for k in range(48):
                l=rng.randint(0,56)
                t=rng.randint(1,57)
                shade[t:t+rng.randint(1,4),l:l+rng.randint(1,12)]+=rng.choice([-1,1])
            for k in range(3):
                row=9+k*18+rng.randint(-4,4)
                for l in range(0,rng.randint(24,58),2):
                    row=max(3,min(58,row+rng.choice([-1,0,0,0,1])))
                    shade[row,l:l+2]-=2
                    shade[row+1,l:l+2]+=1
            if i==3:
                shade=1+(59-y)//14+(x//6)%2+(x%9==1)+(y<5)-((x%11)==0)
                shade[:,1:5]=1
                shade[:,6:9]=2
                shade[:,49:54]+=1
                shade[:,55:59]=1
                shade+=j//2
            out[i*64:i*64+64,j*64:j*64+64]=np.pad(pal[shade.clip(0,7)],((2,2),(2,2),(0,0)),mode='edge')
    png(folder/'T_WW_Scree.png',out)

def uv(t,u,v):
    row,col=divmod(t,4)
    return ((64*col+2.5+59*u)/256,1-(64*row+2.5+59*(1-v))/256)

def stones(poly,kind):
    rng=Random(31+kind)
    layouts=[
        [(0,0,.123,.081,.062),(.146,.003,.049,.038,.03),(-.055,.097,.043,.027,.035),(.067,-.09,.019,.02,.015)],
        [(0,0,.262,.184,.163),(-.21,-.10,.116,.086,.079),(.176,-.107,.098,.092,.062),(.285,.05,.061,.036,.027),(.20,.176,.036,.03,.02)],
        [(0,0,.43,.31,.373),(.306,-.095,.24,.206,.17),(-.289,-.18,.166,.159,.135),(.096,.276,.259,.175,.24),(-.09,-.291,.113,.076,.049),(.315,-.316,.067,.051,.045)]]
    for x,y,rx,ry,h in layouts[kind]:
        n=rng.randint(6,9)
        ang=rng.random()*pi
        outline=[(rx*cos(q*2*pi/n+ang)*rng.uniform(.86,1.17),ry*sin(q*2*pi/n+ang)*rng.uniform(.9,1.15)) for q in range(n)]
        hue=rng.choice([0,0,1,2])*4
        rings=[]
        for scale,level in [(.83,-.36),(1,.38),(.68,.89),(.52,1)]:
            rings.append([(x+a*scale+level*rx*.19,y+b*scale,h*(level+rng.uniform(-.057,.057))) for a,b in outline])
        for idx,(bot,top) in enumerate(zip(rings,rings[1:])):
            for m in range(n):
                k=(m+1)%n
                poly([bot[m],bot[k],top[k],top[m]],hue+([3,1,2][idx] if m%3 else [1,0,2][idx]))
        for verts in [rings[0][::-1],rings[-1]]:
            poly(verts,hue+2,[(.5+.45*cos(m*2*pi/n),.5+.45*sin(m*2*pi/n)) for m in range(n)])

def tuft(poly,kind):
    rng=Random(121+kind)
    for k in range(14 if kind else 10):
        a=k*2.39996
        radius=rng.uniform(.018,.116)
        x,y=radius*cos(a),radius*sin(a)
        h=(.26 if kind else .15)*rng.uniform(.58,1.28)
        dx,dy=cos(a+.36),sin(a+.36)
        w=rng.uniform(.009,.018)
        stem=[]
        for v,m in [(-.1,.49),(.23,1),(.61,.83),(.9,.53),(1,.19)]:
            lean=h*v*v*(.32+radius*4)
            stem.append([(x+dx*lean+q*w*m*dy,y+dy*lean-q*w*m*dx,h*v) for q in [-1,1]])
        for m in range(4):
            l,r=stem[m]
            f,b=stem[m+1]
            poly([l,r,b,f],12+k%4,[(0,m/4),(1,m/4),(1,(m+1)/4),(0,(m+1)/4)])
