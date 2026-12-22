import cv2 as cv
import random
from pen import *
cv.setNumThreads(1)
@lru_cache(4)
def paper(width):
    height=width*9//16
    r=np.random.default_rng(721)
    def texture(sp):
        return cv.resize(r.standard_normal((round(270/sp),round(480/sp))).astype('float32'),(width,height),interpolation=cv.INTER_CUBIC)
    X,Y=np.meshgrid(np.arange(width,dtype='float32'),np.arange(height,dtype='float32'))
    u=width/1920
    # All the cels share the tooth and grain of the same sheet.
    xs=X+u*(.52*texture(.6)+.44*texture(1.6)+.68*texture(4.7)+.39*texture(10))
    ys=Y+u*(.57*texture(.6)+.47*texture(1.6)+.64*texture(4.7)+.42*texture(10))
    grain=texture(.34)*2.65+texture(.72)*1.5+texture(2)*1.2+texture(3.9)*1.18+texture(19)*1.38
    grain+=r.standard_normal((height,width)).astype('float32')*2.0
    vl=texture(26)*.023+texture(4)*.009
    return cv.convertMaps(xs,ys,cv.CV_16SC2),grain,vl,X/(4*u),Y/(4*u)
@lru_cache(3)
def backdrop(width):
    w=round(width*1.16);h=round(w*9/16)
    surface=sk.Surface(w,h);c=surface.getCanvas();c.scale(w/557,w/557)
    b=Brush(c)
    b.shade(grad(162,-5,244,283,'8ab2cb','c3d9de','f2e4d5','ffcda6','dfae9d'))
    r=random.Random(71)
    # Dry streaks and broad cloud banks
    for i in range(18):
        x=r.randint(-20,568);y=r.randint(16,147)
        size=r.uniform(25,90)
        for k in range(26):
            xx=x+r.gauss(0,size*.55)
            yy=y-(xx-x)*.085+r.gauss(0,4)
            b.dot(r.choice(['f9f6e7','fff1d9','ffe3ca']),xx,yy,r.uniform(5,32),r.uniform(1,5),r.uniform(.05,.18))
    for i in range(135):
        x=r.randrange(-70,560);y=r.randrange(135)
        b.line('fffbea',r.uniform(.2,1.7),f'M{x} {y} L{x+36} {y-3}',.18)
    b.shade(radial(424,102,152,'fffbe2','adfff2d1','00ffecc8'))
    for i in range(4):
        points=[(k*6,155+i*26+21*sin(k*.21+i*4)+9*sin(k*.047+1)+r.randrange(-4,5)) for k in range(97)]
        b.shape(['d7bcc1','bea8b7','b09caf','a4879a'][i],'M-10 370 L'+' '.join(f'{x} {y}' for x,y in points)+' 590 370Z',a=.6)
    def spire(x,y,z,body,side,lit):
        t=b.move(x,y,0,z)
        t.shape(body,'M-14 206 L-14 55 -19 51 -18 48 -14 48 -13 38 -17 38 -4 8 0 -3 1 -21 2 -4 7 12 18 39 14 39 15 49 18 49 14 54 14 212Z')
        t.shape(side,'M2 7 L14 37 10 38 11 48 4 48 5 40Z M2 57 L14 54 14 175 5 177Z')
        t.line(lit,1.1,'M0 -4 L-14 37 -12 38 -13 46 M-13 56 L-13 98 M-12 53 L15 51')
        for xx in [-8,-3,5,9]:
            t.line(side,1.8,f'M{xx} 39 L{xx} 46')
            for yy in range(63,105,13):
                t.line(lit if xx==5 else side,1.5,f'M{xx} {yy} L{xx} {yy+7}')
        t.pop()
    for i in range(19):
        x=i*31+r.randrange(-20,35)
        spire(x,r.randint(136,202),r.uniform(.4,.92),'b897a1','c7a2a4','ffe2be')
    for x,y,z in [(322,127,.76),(471,123,.78),(451,112,.51),(116,90,1.1),(411,149,.75),(535,95,1.15)]:
        spire(x,y,z,'9a8699','b0929d','ffe2ba')
    # Aqueduct and far bell tower
    for x in [-2,77,156,235,314,393,472,551]:
        h=b.move(x,186,0,1.02)
        h.shape('8d778c','M-7 165 L-7 10 -10 5 -10 0 85 0 83 9 84 95 72 95 72 54 C72 6 6 4 6 56 L7 163Z')
        h.shape('d7a99d','M4 139 L5 52 C6 0 75 11 72 56 Q68 19 44 20 Q9 22 9 53 L9 150Z')
        h.line('ffe2bf',1.5,'M-9 0 L85 0 M-8 4 L81 4')
        h.pop()
    b.shade(grad(17,107,0,305,'00fff2dc','6cffddb5','82f7c5a5'))
    # A ruined arch frames a slice of sky at the left edge
    b.shape('685d78','M-2 -3 L225 -3 Q117 19 104 93 L103 120 112 120 106 138 93 141 92 360 -1 360Z')
    b.shape('927b92','M197 -1 Q85 40 91 119 L76 116 Q75 52 126 8Z M43 137 L87 140 82 325 52 313Z')
    b.line('cf9793',2.2,'M94 124 Q78 26 197 0 M100 144 L100 239 M17 123 L109 124')
    b.shade(radial(391,153,218,'9ffff2ca','37ffeaba','00ffdeae'))
    img=surface.makeImageSnapshot().toarray(colorType=sk.ColorType.kRGBA_8888_ColorType)[:,:,:3]
    return cv.GaussianBlur(img,(0,0),w/382)
def painted(n,fg,pose):
    height,width=fg.shape[:2]
    maps,grain,vl,x,y=paper(width)
    bg=backdrop(width)
    k=1-pose.hold
    tx=round((55-13*k)*width/480)
    ty=round((40-25*k)*width/480)
    dst=bg[ty:ty+height,tx:tx+width].astype('float32')
    # Film tracking on the peg bar, constant spatial grain.
    rgba=cv.remap(fg,*maps,cv.INTER_LINEAR)
    pix=rgba[:,:,:3].astype('float32')
    alpha=rgba[:,:,3:4].astype('float32')*(1/255.)
    # Cool ambience and reflected sun, in paint rather than hard white.
    pix=(pix*.89+np.float32([23,17,23]))
    sun=np.clip((x*.9-y*.31-157)/233,0,1)+vl
    pix+=np.maximum(sun,0)[:,:,None]*np.float32([49,17,3])
    skylight=np.clip((187-x)/180,0,1)
    pix+=skylight[:,:,None]*np.float32([1,8,14])
    # Sunset rim through the paper edge.
    soft=cv.GaussianBlur(alpha[:,:,0],(0,0),width/301)
    halo=(1-soft)*np.clip((x-65)/253,0,1)
    pix+=halo[:,:,None]*np.float32([90,55,12])
    # A soft band of bounced light travels down as he rises past the arch.
    sweep=np.clip((y+x*.25-45-98*k)/25,0,1)
    pix-=sweep[:,:,None]*np.float32([17,14,9])
    im=dst+(pix-dst)*alpha
    # Thin real-time edge diffusion at cel resolution.
    im=cv.addWeighted(im,.83,cv.GaussianBlur(im,(0,0),max(.4,width/1150)),.17,0)
    im+=grain[:,:,None]
    return im.clip(0,255).astype('uint8')

