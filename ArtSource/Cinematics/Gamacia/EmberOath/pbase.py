"""Ember Oath | a five second, native 320 x 180 Reditus cut.
Run python oath.py 0 20 43 66 95 119 to inspect poses. Run with no arguments for all layers.
"""
from pathlib import Path
from math import sin,cos,pi,exp,atan2,radians,floor,ceil,sqrt
import os,sys,random
import numpy as np
from PIL import Image, ImageDraw
root=Path(__file__).resolve().parent
cache=Path(os.environ.get('OATH_CACHE',root/'cache'))
cache.mkdir(exist_ok=True,parents=True)
W,H=320,180
# Ink, steel, gold, azure, madder, bone, atmosphere, stone, fire, silk.
ramps=['0b0b1d 14142a 22223c 353354 4c4c70 747996 9aa3bc bdd5d6 e5f8e5',
       '301632 522136 823535 bd5930 e88c39 ffc55a ffe79a fffcca',
       '081730 102d51 144971 176799 168ec0 25bbd2 69eced c6fffb fffff4',
       '270f28 4c1231 801a35 b12135 e14230 fd6c35 ffa046 ffd47e',
       '291930 49304a 714459 a66965 d99a72 f9c687 ffeabd fffff1',
       '392047 552452 6a2b53 8f3857 b54650 dc534c f27446 ff994d ffb85a ffd77b ffeeb0 fffedf',
       '17132a 281932 40203a 633049 884351 b96155 e18450 fec175',
       '293458 395281 517fb1 87bbc8 e0fffa 13dfed 18adfa 416ce6',
       '120d22 231329 3c2036 55304b 774661 a95b65 e9916d ffcb91']
I,G,B,R,V,S,M,F,T=[[tuple(bytes.fromhex(x)) for x in row.split()] for row in ramps]
K=I[0]
rng=random.Random
def pos(X):return int(round(X))
def ease(a,b,t=None):
    if t is None:t=f
    u=max(0,min(1,(t-a)/(b-a)))
    return u*u*(3-2*u)
def keys(*p,t=None):
    if t is None:t=pose
    return p[0][1]+sum((b[1]-a[1])*ease(a[0],b[0],t) for a,b in zip(p,p[1:]))
def canvas(size=(W,H)):
    return Image.new('RGBA',size)
class Pen:
    def __init__(self,im,dx=0,dy=0,rot=0,pivot=(0,0),scale=1):
        self.d=ImageDraw.Draw(im)
        self.image=im
        a=radians(rot)
        self.c=cos(a)*scale; self.sn=sin(a)*scale
        self.dx=dx+pivot[0]*(1-self.c)+pivot[1]*self.sn
        self.dy=dy+pivot[1]*(1-self.c)-pivot[0]*self.sn
    def xy(self,x,y):
        return pos(self.dx+self.c*x-self.sn*y),pos(self.dy+self.sn*x+self.c*y)
    def pts(self,v):return [self.xy(x,y) for x,y in zip(v[::2],v[1::2])]
    def p(self,col,*v):self.d.polygon(self.pts(v),fill=col)
    def l(self,col,*v,w=1):self.d.line(self.pts(v),fill=col,width=w)
    def s(self,col,*v):
        for pt in self.pts(v):self.d.point(pt,col)
    def e(self,col,x,y,a,b):
        x,y=self.xy(x,y)
        self.d.ellipse((x-a,y-b,x+a,y+b),fill=col)
    def hatch(self,col,x,y,n,dx=2,dy=1,sl=-3,h=3):
        for i in range(n):
            X=x+i*dx;Y=y+i*dy
            self.l(col,X,Y,X+sl,Y+h)
    def box(self,col,x,y,w,h):
        self.p(col,x,y,x+w-1,y,x+w-1,y+h-1,x,y+h-1)
def mix(a,b,u):
    return tuple(round(a[i]*(1-u)+b[i]*u) for i in range(3))
def add(im,sprite,xy=(0,0)):
    im.alpha_composite(sprite,tuple(map(pos,xy)))
def glint(p,x,y,r,col,core):
    p.l(col,x-r,y,x+r,y)
    p.l(col,x,y-r*.67,x,y+r*.67)
    p.p(core,x-r*.6,y,x-1,y-1,x,y-r*.42,x+1,y-1,x+r*.6,y,x+1,y+1,x,y+r*.42,x-1,y+1)
    p.s(core,x+r+2,y,x-2-r,y)
def wind(d,x,y,len_,height,phase,tail=0,ragged=1):
    # ribbons with a rolling tension wave, doubled folds and torn hems
    p=Pen(d)
    top=[];bot=[];mid=[];fold=[];hem=[]
    N=max(7,int(abs(len_)/4))
    for i in range(N+1):
        u=i/N
        X=x+len_*u
        Y=y+tail*u+height*u*(.61*sin(phase-u*6.8)+.2*sin(phase*1.3-u*12))
        width=height*(1-u*.52+sin(phase-u*7)*u*.24)
        top.extend((X,Y));bot.extend((X-(i==N)*len_*.11,Y+width+(i%3==0)*u*ragged))
        mid.extend((X,Y+width*.55));fold.extend((X,Y+width*(.18+u*.2*sin(u*9-phase))))
        hem.extend((X,Y+max(1,width*.087)))
    def fill(col,a,b):
        p.p(col,*a,*(q for k in range(len(b)-2,-1,-2) for q in b[k:k+2]))
    fill(R[1],top,bot)
    fill(R[3],top,mid)
    fill(R[4],top,fold)
    fill(R[6],top,hem)
    p.l(R[0],*bot)
    p.l(R[5],*top)
    p.l(R[2],*mid)
def sky(t,sx,sy,shot):
    a=canvas();p=Pen(a)
    # Stepped colour bands around a low sun.
    y,x=np.mgrid[0:H,0:W]
    j=((x%2)*2+y%2-.5)/6
    L=np.hypot((x-sx)*.56,(y-sy)*1.19)
    idx=(10.65-L/13.35+j*.57+np.sin(x*.051+y*.04)*.16).astype(int).clip(0,10)
    sky=np.array(S,dtype='uint8')[idx]
    a=Image.fromarray(sky).convert('RGBA');p=Pen(a)
    r=rng(74)
    for i in range(93):
        xx=(r.uniform(0,480)-t*r.uniform(.06,.28))%480-100
        yy=r.randint(-8,111)
        if (xx-sx)**2+(yy-sy)**2<32**2:continue
        w=r.randint(9,64)
        h=r.choice([1,1,2,3,5,8])
        val=max(0,min(8,round(9.6-sqrt(((xx-sx)*.59)**2+((yy-sy)*1.2)**2)/13)))
        p.p(S[val],xx-w*.6,yy,xx-w*.3,yy-1,xx-w*.15,yy-h,xx+w*.29,yy-h*.6,xx+w*.38,yy-1,xx+w*.6,yy,xx,yy+1)
        p.l(S[val+1],xx-w*.34,yy+1,xx+w*.4,yy+1)
        if h>3:p.l(S[min(10,val+2)],xx+w*.17,yy+3,xx+w*.45,yy+3)
    r0=(29,42,37)[shot]
    p.e(S[9],sx,sy,r0+3,r0+3)
    p.e(S[10],sx,sy,r0+1,r0+1)
    p.e(S[11],sx,sy,r0,r0)
    for i in range(11):
        yy=sy+r0*.36+r.uniform(-5,31)
        xx=sx+r.uniform(-50,34)-t*.22
        p.l(S[8+i%3],xx,yy,xx+r.randrange(10,56),yy)
    return a
def spires(im,t,offset,sx,level):
    p=Pen(im);r=rng(level+11)
    x=-57+offset
    while x<357+offset:
        w=r.randint(5,19)
        h=r.randint(6,39)+(r.random()<.12)*17
        y=105+level*17-h+11*sin(x*.028)
        i=min(6,(1 if level else 3)+int(abs(x-sx)<65)+r.randint(0,1))
        col=S[i] if not level else M[i+1]
        lit=S[min(9,i+4)]
        p.box(col,x,y,w,156)
        m=x+w//2
        if w>7:
            peak=y-r.randint(5,22)
            p.p(col,x-1,y,m-1,peak,m,peak-6,m+2,peak,x+w+1,y)
            p.l(lit,x+w,y,m,peak)
            p.l(col,x-2,y,x+w+2,y)
            p.l(lit,x+2,y+2,x+w,y+2)
            for j in range(4):
                p.box(lit,x+2+(w-4)*(j%2),y+6+10*(j//2),1,4)
            if w>12:
                p.box(col,x-2,y+4,2,44)
                p.box(col,x+w,y+4,2,55)
                p.s(lit,m,peak-5,x+w-2,y-3,x+3,y+4)
        x+=w+r.randint(-3,4)
def cube_texture(w,h,base,seed,trim=False):
    r=rng(seed)
    ar=np.full((h,w),base,np.int16)
    for v in range(0,h,7):
        for u in range(-12 if v%2 else 0,w,16):
            a=max(u,0);b=min(u+16,w)
            ar[v:v+7,a:b]+=r.choice([0,0,0,1,-1])
            ar[v,a:b]-=1
            ar[v:v+7,a]-=1
            ar[v+1:v+2,a+1:min(b,a+r.randint(3,14))]+=1
            for _ in range(4):
                k=v+r.randint(1,6);j=r.randint(a,max(a,b-1))
                ar[k:k+1,j:j+r.choice([1,1,2,3])]+=r.choice([-1,1])
    if trim:
        ar[1:3,:]+=2;ar[-2:,:]-=1
        ar[:,0:2]+=2
    return np.array(M,dtype='uint8')[ar.clip(0,7)]
# Axial perspective renderer. Each pier has a face and a sunward return.
# Orthogonal UV coordinates are attached to each plane in the bridge's local space.
tex={}
def bridge(im,cx,cy,cz,px,hy):
    p=Pen(im)
    focal=185
    def project(x,y,z):
        q=focal/(z-cz)
        return px+(x-cx)*q,hy-(y-cy)*q
    def wall(x,y,z,X,Y,Z,light,seed,trim=False):
        A,B=project(x,y,z); C,D=project(X,Y,Z)
        left,right=sorted([pos(A),pos(C)])
        top,bottom=sorted([pos(B),pos(D)])
        if right<0 or left>=W or bottom<0 or top>=H or right<=left:return
        tw=max(2,round((abs(X-x)+abs(Z-z))*16));th=max(2,round(abs(Y-y)*16))
        key=(tw,th,light,seed,trim)
        if key not in tex:tex[key]=cube_texture(*key)
        ar=tex[key]
        if z==Z:
            out=Image.fromarray(ar).resize((right-left+1,bottom-top+1),Image.Resampling.NEAREST)
            im.paste(out,(left,top))
            return
        u,v=np.mgrid[max(0,left):min(W,right+1),0:H]
        if not u.size:return
        invz=(u-px)/(focal*(x-cx))
        depth=1/np.where(invz>0,invz,.0001)
        U=(cz+depth-z)/(Z-z)
        V=(cy+(hy-v)*depth/focal-y)/(Y-y)
        good=(V>=0)&(V<1)
        U=(U*tw).astype(int).clip(0,tw-1)
        V=(V*th).astype(int).clip(0,th-1)
        col=np.empty((*u.shape,4),dtype='uint8')
        col[:,:,:3]=ar[V,U];col[:,:,3]=good*255
        add(im,Image.fromarray(col.transpose(1,0,2)),(max(0,left),0))
    def block(x,y,z,w,h,seed,base=2,band=False):
        X=x+w/2;A=x-w/2
        if X<cx:wall(X,y,z,X,y-h,z+1.4,base+2,seed,band)
        if A>cx:wall(A,y,z,A,y-h,z+1.4,base+1,seed,band)
        wall(A,y,z,X,y-h,z,base,seed,band)
        a,b=project(A,y,z);u,v=project(X,y,z)
        p.l(M[min(base+4,7)],a,b,u,b)
        p.l(M[base-1],a,b+1,a,project(A,y-h,z)[1])
    for j in [-3,-2,-1,0,1,2]:
        x=j*8
        if j in [-1,0]:continue
        for k in range(17):
            a=pi*k/17;b=pi*(k+1)/17
            u=x+4-3.36*cos(a);v=x+4-3.36*cos(b)
            p.p(M[2+k%2],*project(u,6.6,8),*project(u,3.2+3.36*sin(a),8),*project(v,3.2+3.36*sin(b),8),*project(v,6.6,8))
        block(x+4,7.1,7.96,8,.66,45,2,True)
    for n in ([-3,-2,-1,2,3] if f>=60 else [-3,-2,-1,1,2,3]):
        x=n*8
        z=7.8
        block(x,4.1,z,1.55,7,n)
        block(x,3.7,z-.11,2.05,.56,18,2,True)
        block(x,3.08,z-.09,1.84,.26,17,2)
        block(x,6.9,z,1.05,3,n*17,2)
        for h in (4.3,5.6,6.7):block(x,h,z-.05,1.39,.18,n*19,2)
        for s in [-.36,.06,.41]:
            block(x+s,6.9+abs(sin(n+16*s))*.81,z,.36,.97,23)
    # Truncated front colonnade
    for n in (-1,1):
        x=n*6.1+(2.35 if f>=60 and n>0 else 0)
        block(x,8.4,2,1.28,11,n*21,1)
        block(x,4.4,1.82,1.8,.65,13,2,True)
        block(x,3.7,1.92,1.52,.19,8,1)
        block(x,1.18,1.9,1.8,.24,5,2,True)
        block(x,1,1.8,1.98,2,2,1)
        a,b=project(x,4.28,1.76)
        scale=focal/(1.76-cz)
        for i in range(6):
            endx=a+(-.41+i*.14)*scale
            endy=b+scale*(2.1+sin(i*27)*.28)
            p.box(R[[1,2,2,1,2,3][i]],endx,b,.15*scale,endy-b)
        rose=Pen(im,a-6,b+scale*.42)
        for j,row in enumerate(['....hhh.....','..hhwwwhhh..','.hwrrhhrwwh.','hwrhwwrhrwh.','hrhwrhrwhrrh','hrhwhwwrwhwh','hrrhrrrhwrwh','.hwrhhhrrwh.','..hwwrrhwh..','...hhwwhh...','.w...hh...w.','..ww.hh.ww..','....hwwh....','.....hh.....']):
            for k,col in enumerate(row):
                if col!='.':rose.s({'w':G[6],'r':R[3],'h':G[4]}[col],k,j)
def ground(pic,cx,cy,cz,px,hy,sx):
    # Project the courtyard's paving texture using inverse depth.
    h0=pos(hy+185*cy/(8-cz))
    if h0>=H:return
    v,u=np.mgrid[h0:H,:W]
    d=185*cy/(v-hy)
    X=(u-px)*d/185+cx
    Z=d+cz
    tx=25*X;tz=25*Z
    ar=tex['road']
    val=ar[tz.astype(int)%384,tx.astype(int)%384]
    val+=((v-h0)<11)*1-(v>144)*1
    val+=((abs(u-sx)<(v-hy)*.59)&(val>1)).astype(int)
    ar=np.array(M,dtype='uint8')[val.clip(0,7)]
    pic.paste(Image.fromarray(ar),(0,h0))
    p=Pen(pic)
    for y0 in (0,1.2,4.7,6.1):
        a=hy+185*cy/(y0-cz)
        p.l(M[5],0,a,W,a)
        p.l(M[1],0,a+2,W,a+2)
    r=rng(88)
    for i in range(90):
        Z=r.uniform(-1,7)
        X=r.uniform(-10,10)
        k=185/(Z-cz)
        x=px+(X-cx)*k
        y=hy+cy*k
        b=r.randint(2,6)
        p.p(M[1],x,y,x+6,y-b,x+9,y,x+15,y+1,x-5,y+1)
        p.l(M[5],x+1,y-1,x+6,y-b,x+7,y-b)
def roadtex():
    a=np.full((384,384),3,dtype=np.int16)
    r=rng(122)
    for i in range(0,384,24):
        for j in range(-16,384,32):
            u=j+16*(i%48==0)
            a[i:i+24,max(u,0):u+32]+=r.randint(-1,1)
            a[i:i+2,max(u,0):u+32]-=2
            a[i+2,max(u,0):u+r.randrange(21,32)]+=1
            a[i:i+24,u%384]-=2
    for i in range(5800):
        x=r.randrange(384);y=r.randrange(384)
        a[y,x:x+r.randint(1,4)]+=r.choice([-1,1])
    return a
tex['road']=roadtex()
def court(t):
    if t<32:
        q=ease(0,36)
        sx=122+5*q;sy=59-6*q
        cx=-1.26+q*.83;cy=1.22-q*.14;cz=-7.6+q*1.46;px=161+q*8;hy=99-q*4
        shot=0
    elif t<60:
        q=ease(32,62)
        sx=36+10*q;sy=71-7*q
        cx=1.5+q*.7;cy=1.46;cz=-3.9+q*.17;px=208;hy=123-q*6
        shot=1
    else:
        q=ease(60,89)
        sx=268-10*q;sy=79-26*q
        cx=-1.1-.8*q+.24*ease(90,120);cy=1.12;cz=-3.8-q*.58;px=97;hy=116+q*9
        shot=2
    im=sky(t,sx,sy,shot)
    for i in range(2):spires(im,t,pos(-cx*(2+i)),sx,i)
    if shot==0:ground(im,cx,cy,cz,px,hy,sx)
    bridge(im,cx,cy,cz,px,hy)
    return im,(cx,cy,cz,px,hy),sx,sy

