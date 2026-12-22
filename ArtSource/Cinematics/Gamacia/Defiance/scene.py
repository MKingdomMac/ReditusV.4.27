from pixel import *
from functools import lru_cache
ramp(128,'291831 422241 63304c 813456 a23b51 bc4451 db5949 ec7246 f9944b ffa555 ffc069 ffd582 ffe4a1 fff2b7 fffada ffffef')
ramp(144,'140f25 23132d 361830 50203a 692740 883445 a23c46 bc4c45 d55c3c ed8145 ffad50 ffd67c fff9c2')
ramp(160,'19122a 211830 281a30 361c32 462136 622735 823038 9e373a b84a38 f27339 fd863d ffba65')
A=128;M=144;L=160
Y,X=np.mgrid[:H,:W].astype('float32')
# Ordered half shades in the sky
noise=((X%2+2*Y%2)%4)/5
def sky(n,q):
    x=363+9*q
    y=47+18*q
    d=np.hypot((X-x)*.42,(Y-y)*.77)
    value=12.8-.087*d+noise*.65+np.sin(.04*X+.21*Y)*.23+np.cos(Y*.052)
    sky=Image.fromarray(np.uint8(A+value.clip(1,13)))
    r=random.Random(417);p=Cel(sky)
    for i in range(105):
        cx=(r.randrange(0,703)-n*r.uniform(.10,.44))%703-106
        cy=r.randrange(0,153)+18*q
        j=int(value[min(269,int(cy)),max(0,min(479,int(cx)))])
        w=r.randint(7,62);h=r.randrange(2,12)
        p.p(A+max(2,j-2),cx-w,cy,cx-.6*w,cy-2,cx-.2*w,cy-h,cx+.3*w,cy-h*.4,cx+.5*w,cy-3,cx+w,cy,cx+w*.7,cy+1)
        p.l(A+min(j+1,12),cx-.45*w,cy+2,cx+.84*w,cy+1)
        if i%2==1:p.l(A+min(j+2,13),cx-w*.12,cy+5,cx+w*.49,cy+5)
    for j in [11,12,13,14,15]:
        radius=43+2*(15-j)
        p.oval(A+j,x,y,radius,radius)
    for i in range(14):
        a=r.uniform(290,393)-n*.29
        b=y+r.randint(-5,51)
        p.l(A+r.randint(10,13),a,b,a+r.randint(6,57),b)
    return sky,x,y
@lru_cache(4)
def city(layer):
    # The skyline lives on two planes behind the ruined gallery.
    r=random.Random(371+layer)
    city=Image.new('L',(880,375));p=Cel(city)
    x=0
    while x<830:
        w=r.randrange(9,26)
        y=r.randrange(117,182)+layer*27+24*sin(x*.017)
        val=M+7-3*layer+r.randrange(-1,2)
        peak=y-r.randrange(6,48)
        p.p(val,x,y,x+w*.45,peak+6,x+w*.5,peak-7,x+w*.55,peak+6,x+w,y,x+w,374,x,374)
        p.l(val+2,x+w*.5,peak-7,x+w*.55,peak+6,x+w,y)
        p.l(val+2,x+w-1,y+2,x+w-1,255)
        p.l(val-1,x-2,y-1,x+w+2,y-1,w=2)
        p.l(val+3,x,y,x+w,y)
        for a in range(4):
            for b in range(2):
                p.l(val-2 if r.random()>.32 else M+10,x+2+b*(w-5),y+a*14+5,x+2+b*(w-5),y+a*14+11,w=2)
        if w>18:
            for a in (0,w):
                p.p(val-1,x+a-3,y+34,x+a-2,y+1,x+a,y-10,x+a+2,y+1,x+a+2,y+32)
                p.l(val+2,x+a+1,y,x+a+1,y+6)
        x+=w-r.randint(0,4)
    return city
@lru_cache(8)
def tower(seed):
    # Carved pilasters and broken voussoirs at the edges of the field.
    r=random.Random(seed)
    im=Image.new('L',(190,428))
    p=Cel(im)
    for y in range(50,423,11):
        x=14+r.randint(0,2)
        for j in range(4):
            k=r.choice((2,3,3,4))
            p.p(L+k,x,y,x+18,y,x+18,y+9,x,y+9)
            p.l(L+k+2,x,y,x+17,y)
            p.l(L+k-1,x+1,y+8,x+17,y+8)
            x+=19
    p.p(L+1,5,20,14,21,14,404,6,404)
    p.p(L+2,90,32,103,30,104,421,90,422)
    for v in (103,203,301):
        for s in (0,4,9,22):
            p.p(L+3,0,v+s,108,v+s,108,v+s+5,0,v+s+5)
            p.l(L+6,2,v+s,103,v+s,w=2)
            p.l(L+1,2,v+s+4,103,v+s+4)
        p.l(L+9,91,v+4,108,v+4)
    for i in range(9):
        u=i*.174;v=(i+1)*.174
        p.p(L+3+i%2,179-95*cos(u),88-95*sin(u),179-95*cos(v),88-95*sin(v),179-130*cos(v),88-130*sin(v),179-130*cos(u),88-130*sin(u))
        p.l(L+6,179-95*cos(u),88-95*sin(u),179-95*cos(v),88-95*sin(v))
    p.l(L+7,103,73,103,392)
    p.l(L+4,96,114,96,353)
    return im
def stamp(bg,src,xy,scale,flip=False):
    w,h=src.size
    art=src.resize((round(w*scale),round(h*scale)),Image.Resampling.NEAREST)
    if flip:art=art.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    bg.paste(art,(round(xy[0]),round(xy[1])),art.point([0]+[255]*255))
def scenery(n):
    q=ease(15,33,n)
    bg,x,y=sky(n,q)
    # Perspective division with fixed layer depths.
    for i in range(2):
        s=72/(74-10*i+q*3)
        stamp(bg,city(i),(-150-10*q*(i+1),26+7*i+q*18),s)
    for i in [0,1]:
        s=52/(41+8*q+i*3)
        stamp(bg,tower(i),((475-69*s+q*14) if i else -59*s, -100+q*68),s,bool(i))
    return np.array(bg),x,y
def haze(bg,ax,ay,n):
    # Subtle distance focus: keep distant edges and highlights on pixel centres.
    col=palette[bg].astype('float32')
    def offset(k):return np.roll(col,k,0)+np.roll(col,-k,0)+np.roll(col,k,1)+np.roll(col,-k,1)
    col=(col*4+offset(1)*2+offset(2)+offset(3))*.05
    S=np.exp(-np.square((X-ax)*.009)-np.square((Y-ay)*.011))
    haze=np.exp(-np.square((Y-199)*.014))
    col+=S[:,:,None]*np.array([68,40,10],np.float32)
    col+=haze[:,:,None]*np.array([26,11,9],np.float32)
    beam=(np.sin(X*.074+Y*.066-n*.012)*.28+.72)*np.exp(-((X-ax+(Y-ay)*.61)/76)**2)
    col+=beam[:,:,None]*np.array([29,15,4],np.float32)
    return (col/6).astype('uint8').clip(0,42)*6
def aura(x,y,w,h):
    return np.exp(-np.square((X-x)/w)-np.square((Y-y)/h))
def lighting(n,skull,body,glass,spark,eye,ay):
    # Material-selective light catches and the shadow under the jaw.
    q=ease(14,36,n)
    pulse=.36+exp(-((n-17)/6)**2)*.9
    face=np.where(skull,skull,body)
    v=palette[face].astype('float32')
    rgb=palette[glass].astype('float32')
    for arr,mask in [(v,face),(rgb,glass)]:
        m=(mask>0).astype('int16')
        edging=(1-np.roll(m,1,0))*.57+(1-np.roll(m,-1,1))*.73
        inner=(1-np.roll(m,-3,1)*np.roll(m,3,0))
        hot=(edging+inner*.28)*np.clip((X-104)/230+(.9-Y/255),0,1.06)
        cold=((1-np.roll(m,2,1))*.68+(1-np.roll(m,1,1))*.4)
        gain=(.78+.17*q+np.cos(Y*.02)*.07)+.08*np.cos(X*.023)
        arr*=gain[:,:,None]
        arr+=hot[:,:,None]*np.array([155,93,40],np.float32)
        arr+=cold[:,:,None]*np.array([22,65,89],np.float32)*pulse
    v[(np.roll(skull,10,axis=0)>0)&(skull==0)]*=.44
    v[(np.roll(glass,13,axis=1)>0)]*=.65
    # Sunlight rolling over the enamel and armour
    gleam=np.exp(-((X+.65*Y-(19*n-420))/29)**2)*((face//16==3)|(face//16==4))*(face%16>=6)
    v+=gleam[:,:,None]*np.array([90,93,64],np.float32)
    rgb+=aura(*spark,95,92)[:,:,None]*np.array([15,85,116],np.float32)*pulse
    col=np.where((glass>0)[:,:,None],rgb,v)
    cool=aura(*spark,161,136)*pulse
    col+=cool[:,:,None]*np.array([0,58,106],np.float32)
    col+=aura(323,68,95,105)[:,:,None]*np.array([40,14,3],np.float32)
    flare=exp(-((n-26)/3.5)**2)
    col+=(aura(*eye,15,8)*(.42+flare*.56)+aura(*eye,46,1.04)*flare*.7)[:,:,None]*np.array([122,85,13],np.float32)
    return np.clip(np.rint(col/4)*4,0,255).astype('uint8')
def fx(n,eye,jaw,spark,face):
    # Ash at three depths, sharp shield glints and a timed exhalation
    m=base();p=Cel(m);r=random.Random(27)
    q=ease(15,33,n)
    for i in range(133):
        x=r.randrange(550);y=r.randrange(308);u=r.uniform(.5,1.91)
        x=(x+(1+u*.59)*n+q*11+5*sin(i+n*.114))%550-35
        y=(y-n*u-9*sin(i+n*.073))%308-19
        if not (1<x<W-4 and 2<y<H-2):continue
        if face[round(y),round(x)] and (i%7 or y<175):continue
        if i%5==0:
            p.p(L+3,x,y,x+3,y-1,x+6,y-4,x+2,y-4)
        else:
            k=int(6+4*sin(i+.22*n))
            p.l(R+5,x,y,x+1,y-1)
            p.s(F+min(11,k+2),x+1,y-1)
            if i%6==1:p.l(F+7,x+1,y-1,x+4,y-3)
    if 23<n<=28:rim(p,eye[0]+3,eye[1]-1,9-3*abs(n-26),F+11)
    if 10<=n<=21:rim(p,*spark,19-3*abs(n-16),E+11)
    a=np.array(m)
    pixels=palette[a]
    alpha=np.where(a,255,0).astype('uint8')
    breath=base();v=Cel(breath)
    if n>=44:
        for i in range(3):
            k=ease(44+i*3,64+i*3,n)
            if not 0<k<1:continue
            x0=jaw[0]-5+k*68;y0=jaw[1]-1+k*18
            path=[]
            for j in range(34):
                d=j/33;x=x0+(40+47*k)*d
                y=y0+(10+k*3)*sin(d*6-n*.24+1.5*i)*d-d*d*(36*k+11*i)
                path+=[x,y]
                if j:
                    v.l(int(155*sin(k*pi)*sin(pi*d)),*path[-4:],w=1+int(4*sin(d*pi)*k))
    mist=np.array(breath)
    pick=(alpha==0)&(mist>0)
    pixels[pick]=VAPOR
    alpha[pick]=mist[pick]
    return pixels,alpha
VAPOR=(255,226,170)

