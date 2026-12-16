"""West Works. Palette ramps and cut profiles for the long, narrow faces.
Each swatch is 110 pixels across. The same design is used at both atlas sizes.
"""
import random
import numpy as np

def ramp(s):
    return np.array([list(bytes.fromhex(c)) for c in s.split()],dtype=np.uint8)

# Low reflected light, sky, a slim hot edge and a much broader tarnished face.
# The midpoint of each circumference faces out of the wall.
metals={
    'copper': '1c1721 30212a 4d2d31 68372e 884833 ac6241 cf8857 e7ac71 f8cf93 ffe6b4 fff5d5',
    'steel':  '111621 212536 333745 414955 515e65 6c8086 91a7a5 b4c7bd dcdcc2 f4e8c9 fff8e6',
    'brass':  '251b23 3d2a28 58372a 765031 946138 b48042 dba357 ebbe72 f4d48a ffe5a4 fff8ce',
}
def metal_uv(t,x,y):
    return ((1+x*108)/110,1-(3+36*list(metals).index(t)+y*32)/110)

def pipes():
    img=np.empty((110,110,3),dtype=np.uint8)
    mask=np.empty_like(img)
    for i,(key,palette) in enumerate(metals.items()):
        ink=ramp(palette)
        rnd=random.Random(723+137*i)
        # Two separate bounce lights keep the far side readable in the round.
        val=np.tile(np.array([5,4,3,2,2,3,5,2,1,2,4,6,4,5,7,9,
                              8,6,5,4,3,2,1,2,5,4,2,2,3,4,6,7])[:,None],(1,110))
        for x in range(110):
            if x<4 or x>=106:val[:,x]-=2
            elif x<6 or x>=104:val[:,x]-=1
        for j in range(93):
            x=rnd.randint(4,104)
            y=rnd.randrange(32)
            val[y,x:x+rnd.randint(2,9)]+=rnd.choice([-1,1])
        for x,w in [(6,8),(19,3),(30,16),(48,8),(77,18),(99,4)]:
            val[15,x:x+w]=10
            val[16,x+1:x+w//2+1]=9
        for x,y in [(9,14),(26,18),(62,16),(80,12),(96,18)]:
            val[y,x:x+2]-=3
            val[y+1,x-1:x+1]+=2
        # Oxide gathers in short clusters near the fittings.
        val=np.clip(val,0,10)
        rgb=ink[val]
        rme=np.stack((124-6*val,164+5*val,0*val),axis=2).astype(np.uint8)
        for j in range(28):
            x=rnd.choice([rnd.randrange(2,17),rnd.randrange(94,106),rnd.randrange(8,103)])
            y=rnd.choice([6,8,10,12,19,20,22,25,27])
            for dx,dy,t in [(0,0,0),(1,0,0),(1,1,1),(2,1,1),(0,1,2)]:
                rgb[y+dy,x+dx]=[(63,39,38),(113,66,41),(166,108,66)][t]
                rme[y+dy,x+dx]=(185,51,0)
        # Mineral bloom gathers under the collar. Keep the brightest strip clean.
        for x in (3,6,102,105):
            for z in (5,20,26):
                for j in range(rnd.randrange(2,6)):
                    a=x+rnd.choice([-1,0,0,1])
                    rgb[z+j,a]=[(39,53,53),(46,82,78),(74,108,94),(129,148,114)][rnd.randrange(4)]
                    rme[z+j,a]=(197,32,0)
        for dest,s in [(img,rgb),(mask,rme)]:
            start=i*36+3
            dest[start:start+32]=s
            dest[max(0,start-2):start]=s[:1]
            dest[start+32:start+34]=s[-1:]
    for a in (img,mask):
        a[0]=a[1]
        a[-1]=a[-2]
    return img,mask

# Width and the pixel cuts at each end from top to bottom.
profiles=[
 (108,[4,1,1,0,1,2,2,8,4,2,1,1,2],[6,5,3,2,0,1,2,2,1,5,8,3,5]),
 (99,[5,4,1,1,3,6,1,1,1,2,4,7],[2,2,4,3,2,1,0,1,3,10,6,5]),
 (82,[1,1,3,4,8,1,0,1,2,4,6],[9,8,3,2,3,2,1,0,2,1,4]),
 (71,[2,0,2,2,4,3,1,5,6],[2,5,4,1,2,7,3,2,4]),
 (69,[5,2,3,9,2,0,1,1,3],[4,3,2,1,2,0,3,5,8])]
def plank_uv(style,x,y):
    return ((1+x)/110,1-(2+16*style+y)/110)

def stock():
    img=np.full((110,110,3),(36,24,29),dtype=np.uint8)
    mask=np.full_like(img,(230,0,0))
    for i,(w,left,right) in enumerate(profiles):
        h=len(left)
        rgb=img[2+16*i:2+16*i+h,1:w+1]
        rme=mask[2+16*i:2+16*i+h,1:w+1]
        pal=ramp(['19151a 352329 523332 704437 905c40 b77e52 d3a06a f4cc91',
                  '1c171e 36292a 573d37 805741 a37650 bf9565 e1bf84 ffe0a8',
                  '16141e 33232b 4a3334 69463a 865c48 a97c5b c3966b d8b983'][i%3])
        rng=random.Random(311+i*33)
        knot=[33,60,27,41,26][i]
        val=np.full((h,w),4,dtype=int)
        val[0,:]=6
        val[-1,:]=0
        val[-2,:]=2
        # Cut grain wraps around a small eye. Individual runs are stepped.
        for j in range(1,h-2):
            x=0
            while x<w:
                length=rng.randint(3,16)
                for k in range(x,min(w,x+length)):
                    bend=int(abs(k-knot)<8)+int(abs(k-knot)<4)
                    y=j+(-1 if j<h//2 else 1)*bend
                    if 0<y<h-2:val[y,k]=3+(j%2)+(x//5+j)%2
                x+=length
        for x in range(w):
            if x%25 in (1,2,11,12,13):val[0,x]=5
            if x%23 in (3,4,7,8,9):val[1,x]=6
            if x%17 in (3,4,5,15):val[h-3,x]=2
        for x,wid,y in [(knot-13,10,h//2-1),(knot+3,19,h//2),(22,13,2),(w-31,14,h-4)]:
            val[y,x:x+wid]=2
            val[y+1,x+2:x+wid-2]=5
        a=h//2-1
        val[a:a+3,knot-3:knot+4]=[[3,2,1,1,1,2,3],[2,1,0,0,2,1,2],[5,5,6,5,5,4,4]]
        for j,(l,r) in enumerate(zip(left,right)):
            val[j,l:l+2]=[2,5]
            val[j,w-r-2:w-r]=[4,1]
            if l>5:val[j,l:l+5]=1
            if r>5:val[j,w-r-6:w-r]=1
        rgb[:]=pal[val]
        for x,y in [(10,h//2-1),(w-11,h//2)]:
            nail=ramp('17151d 323039 706762 b9b5a0 ffe6af')
            rgb[y-1:y+3,x-1:x+2]=nail[[[1,4,3],[0,2,1],[0,1,0],[2,0,2]]]
            rme[y-1:y+2,x-1:x+2]=(88,184,0)
    # Stock for bridge webs and the water tower frame, trimmed to length.
    pal=ramp('111820 222331 27343c 36464a 465c60 6a817d 97a39a eace96')
    v=np.tile([1,6,5,4,1,0,2,3,3,3,4,4,4,4,3,2,2,1,0,4,5,3,2,0],(110,1)).T
    rng=random.Random(782)
    for j in range(65):
        y=rng.randrange(24)
        x=rng.randrange(110)
        v[y,x:x+rng.randint(1,12)]+=rng.choice([-1,1])
    for x in range(7,109,15):
        for y in [8,15]:
            v[y-1:y+2,x-1:x+2]=[[4,7,5],[1,5,1],[2,0,1]]
    img[84:108]=pal[v.clip(0,7)]
    mask[84:108]=(122,145,0)
    img[108:]=img[107]
    mask[108:]=mask[107]
    return img,mask

def tiles():
    return [('caution',pipes()),('plate',stock())]
