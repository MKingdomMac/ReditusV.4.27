"""Pixel surfaces generated on Blender's texel grid. No external images needed."""
import math, random, zlib, struct
import numpy as np

def png(path,data):
    def chunk(t,p):
        return struct.pack('>I',len(p))+t+p+struct.pack('>I',zlib.crc32(t+p))
    h,w,_=data.shape
    path.write_bytes(bytes.fromhex('89504e470d0a1a0a')+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(bytes([0])+line.tobytes() for line in data),9))+chunk(b'IEND',b''))

def color(s): return tuple(bytes.fromhex(s))
colors={
 'ink':'25232a','steel':'606873','white':'d9c497','amber':'ffb447','brass':'c7853e','copper':'a45332','teal':'3e7878','red':'9c3d29',
 'brick':'98523c','glass':'2d4a56','grate':'52443f','tread':'443a3d','wood':'875535','coal':'34303b','stripe':'e3ab4d','cargo':'a65e39',
 'shingle':'3d5254','plate':'416666','oxide':'93472e','wall':'966044','yellow':'b77a3f','lamp':'605c52','standard':'75251f','boiler':'50585b',
 'gauge':'ad9f7d','caution':'813326','door':'495354','lit':'465959','wheel':'936642','ore':'82543d','patch':'7e8372','iron':'413c3b'
}
def uv(tile,u,v):
    i=list(colors).index(tile)
    return ((64*(i%8)+4.5+55*u)/512,1-(64*(i//8)+4.5+55*(1-v))/256)

def atlas(out):
    buf=np.zeros((256,512,3),dtype='uint8')
    packed=buf.copy()
    rng=random.Random(2194)
    for i,(k,h) in enumerate(colors.items()):
        c=np.array(color(h))
        a=np.zeros((56,56,3),dtype='uint8')
        def rect(x,y,w,h,q):
            if x+w<=0 or y+h<=0:return
            a[max(0,y):y+h,max(0,x):x+w]=color(q) if type(q)==str else np.clip(c*q,0,255)
        rect(0,0,56,56,1)
        for j in range(125):
            x,y=rng.randrange(56),rng.randrange(56)
            rect(x,y,rng.randrange(1,7),rng.randrange(1,4),rng.choice([1.08,.82,.95,1.13]))
        if k in ['brick','shingle','wall']:
            rect(0,0,56,56,.46)
            for y in range(0,56,7):
                for x in range(-7*(y//7%2),56,14):
                    b=rng.choice([.82,.95,1.08,1.15,.92])
                    rect(x,y,13,6,b)
                    rect(x+1,y,11,1,b*1.21)
                    rect(x+1,y+5,12,1,b*.79)
                    rect(x+rng.randrange(10),y+2,3,1,b*.85)
        if k in ['plate','oxide','yellow','boiler','cargo','teal','door','patch','iron']:
            for x in ([0,28] if k in ['plate','boiler','cargo','door'] else [0]):
                rect(x,0,1,56,.5);rect(x+1,0,1,56,1.3)
            for x in [4,50]:
                for y in [4,48]:
                    rect(x,y,3,4,.48);rect(x,y,2,2,1.5)
            for j in range(16):
                x,y=rng.randrange(56),rng.choice([rng.randrange(4),rng.randrange(48,56)])
                rect(x,y,rng.randrange(1,6),rng.randrange(2,6),'714033')
                rect(x,y,2,1,'d38a58')
        if k in ['stripe','caution']:
            for y in range(56):
                for x in range(56):
                    if (x+y//2)%14<7:rect(x,y,1,1,'362e30' if k=='stripe' else 'dcb681')
        if k in ['grate','tread','wood','door']:
            for y in range(0,56,7):
                rect(0,y,56,2,.49);rect(0,y+2,56,1,1.45)
                if k=='wood':rect(rng.randrange(30),y+4,rng.randrange(9,26),1,.7)
        if k in ['glass','lit']:
            for y in range(56):
                rect(0,y,56,1,.73+.42*y/56)
                rect(31-y//2,y,7,1,1.24)
                rect(41-y//2,y,2,1,1.18)
            if k=='lit':
                for x in [0,14,28,42,54]:rect(x,0,2,56,'30282b')
                for y in [0,18,36,54]:rect(0,y,56,2,'30282b')
                for x,y in [(2,20),(16,38),(30,2),(44,20)]:
                    rect(x,y,11,16,'18191d')
                    for l in range(4):
                        rect(x+l,y,1,7-2*l,'85938a')
                        rect(x+9-l,y+10+2*l,1,6-2*l,'526566')
            for n in range(3):
                for j in range(15):
                    x=32+int((j+1)*[.91,-.53,-.86][n])+j%2
                    y=19+j*(1 if n==1 else -1)
                    rect(x,y,1,2,'93a090' if j<10 else '1b2329')
            if k=='glass':
                for y in range(29):
                    rect(0,y,9+(y%4)-y//4,1,'18181c')
                    rect(4,55-y,11-y//3,1,'151f23')
        if k=='gauge':
            for y in range(56):
                for x in range(56):
                    d=math.hypot(x-28,y-28)
                    if d>24 or (20<d<23 and int(math.atan2(y-28,x-28)*5)%2):rect(x,y,1,1,'30232a')
                if 10<=y<31:rect(55-y,y,3,1,'bc382b')
        rect(0,0,56,1,1.38);rect(0,54,56,2,.48)
        # Cloudy corrosion eats into the paint along seams, with individual rust streaks.
        if k not in ('coal','ore','ink'):
            rust=k in ('plate','oxide','yellow','boiler','stripe','copper','steel','white','iron','door','brass','teal','patch')
            weather=random.Random(9000+i)
            for j in range(24 if rust else 9):
                x=weather.randrange(56)
                y=weather.choice([weather.randrange(7),weather.randrange(47,56),weather.randrange(56)])
                w=weather.randrange(2,10 if rust else 6)
                h=weather.randrange(2,9)
                for v in range(h):
                    l=weather.randrange(0,3)
                    if rust:
                        rect(x+l,y+v,w,1,'633d31')
                        rect(x+l+1,y+v,max(1,w-3),1,weather.choice(['834531','9e5534','915337','683629']))
                        if v==h-1:rect(x+l,y+v,w//2,1,'c5824c')
                    else:rect(x+l,y+v,w,1,weather.choice([.54,.72,.62]))
                rect(x+1,y+h,1,weather.randrange(3,15),'5d382a' if rust else .47)
            if k in ('shingle','wood','brick','grate','tread','door','copper'):
                for y in range(56):
                    x=15+(y//7%3)*3+y%3
                    rect(x,y,1+int(y%11==0),1,'292324')
            if k=='boiler':
                for y in range(18):a[y]=(a[y]*(.32+.67*y/18)).astype('uint8')
        x,y=i%8*64,i//8*64
        buf[y:y+64,x:x+64]=np.pad(a,((4,4),(4,4),(0,0)),mode='edge')
        packed[y:y+64,x:x+64]=(150,80,0) if k not in ['brick','wall','coal','wood','ore'] else (235,0,0)
        if k in ['lamp','lit','glass','amber']:packed[y:y+64,x:x+64]=(173,10,0)
    buf,packed=finish_atlas(buf,packed,out)
    assert not np.any(packed[:,:,2]), 'The abandoned works have no powered lights'
    import machinery
    machinery.atlas(out,buf,packed)
    png(out/'T_WestWorks.png',buf)
    png(out/'T_WestWorks_RME.png',packed)

def finish_atlas(buf,packed,out):
    """Keep the normalized UV layout used by the old pipe and rigging kits.
    220 texels per panel with 18px gutters, laid out in 8 x 4 cells.
    """
    from pathlib import Path
    import bpy
    def boost(a):return a.repeat(4,axis=0).repeat(4,axis=1)
    buf,packed=boost(buf),boost(packed)
    gen=random.Random(325)
    pick=gen.choice
    def put(key,a,rme):
        i=list(colors).index(key)
        y,x=i//8*256,i%8*256
        assert a.shape==(220,220,3)
        buf[y:y+256,x:x+256]=np.pad(np.clip(a,0,255).astype('uint8'),((18,18),(18,18),(0,0)),mode='edge')
        packed[y:y+256,x:x+256]=rme
    # The cloth is UV mapped to the provided house standard, including the split tail.
    flag=bpy.data.images.load(str(Path(__file__).parent/'HouseStandard.png'))
    h,w=flag.size[1],flag.size[0]
    rgb=np.array(flag.pixels[:]).reshape(h,w,4)[::-1,:,:3]
    rgb=rgb[np.arange(220)*h//220][:,np.arange(220)*w//220]
    put('standard',np.rint(rgb*255),(244,0,0))
    bpy.data.images.remove(flag)
    def panel(bg):return np.tile(np.array(color(bg),dtype=float),(220,220,1))
    def rect(x,y,w,h,q):
        if w>0 and h>0 and x+w>0 and y+h>0:
            a[max(y,0):y+h,max(x,0):x+w]=color(q) if type(q)==str else q
    def age(n,pal):
        for _ in range(n):
            x,y=gen.randrange(220),gen.randrange(220)
            rect(x,y,gen.randint(1,4),gen.randint(1,2),pick(pal))
    for key,pal in [('wall','854039 a2523d 6e3636 903b2f 723d3b 844039 633737 934a3b 873332'),('brick','6e3433 59312f 673331 4d3133 783936 824436 503136'),('patch','75685f 645958 5a5050 584e51 79655b 897567 6e6061')]:
        a=panel('382930' if key!='patch' else '292934')
        unit=11 if key!='patch' else 20
        for row,y in enumerate(range(0,220,unit)):
            for x in range(-(row%2)*unit,220,unit*2):
                c=np.array(color(pick(pal.split())))
                width=unit*2-2
                rect(x,y+1,width,unit-2,c)
                rect(x+1,y+1,width-2,1,c*1.45+11)
                rect(x+1,y+2,width-1,1,c*1.15)
                rect(x,y+2,1,unit-4,c*1.25)
                rect(x+width-1,y+1,1,unit-2,c*.57)
                rect(x,y+unit-2,width,1,c*.54)
                for _ in range(6):
                    rect(x+gen.randrange(width-4),y+gen.randrange(1,unit-3),gen.randrange(1,5),gen.randrange(1,3),c*pick([.68,.81,.93,1.22]))
                if gen.random()<.15:
                    l=x+gen.randrange(width-4)
                    for j in range(unit-2):
                        rect(l,y+j+1,1,1,c*.48)
                        l+=pick([0,-1,0,1])
        for i in range(40):
            x,y=gen.randrange(220),gen.randrange(220)
            q=gen.randint(1,6)
            a[y:y+gen.randrange(8,53),x:x+q]*=gen.uniform(.64,.92)
        # Deliberately stepped soot deposits.
        for x in range(0,220,3):
            m=round(12+7*math.sin(x*.065)+gen.random()*6)
            a[0:m,x:x+3]*=.75
            a[0:m//3,x:x+3]*=.63
        put(key,a,(236,0,0))
    for key,cold,base,high in [('shingle','0e171f','255163','62969a'),('teal','0d1722','253641','506975'),('door','17181e','384e48','777461')]:
        a=panel(cold)
        step=22 if key=='shingle' else 44
        for x in range(0,220,step):
            c=np.array(color(base))*gen.uniform(.87,1.15)
            rect(x+1,0,step-4,220,c)
            rect(x+1,0,2,220,high)
            rect(x+3,0,2,220,c*.58)
            rect(x+step-5,0,2,220,c*.72)
            for i in range(35):
                y=gen.randrange(220)
                rect(x+gen.randint(5,step-6),y,gen.randint(1,3),gen.randint(2,26),c*pick([.7,.85,1.15,1.2]))
            for y in [4,112,209]:
                rect(x+6,y,4,5,cold)
                rect(x+6,y,3,2,'ad9373')
        for _ in range(55):
            x,y=gen.randrange(216),pick([gen.randrange(20),gen.randrange(200,220),gen.randrange(220)])
            for j in range(4):
                rect(x+j,y+gen.randint(-2,3),1,gen.randint(2,8),pick(['633831','9c583b','3e2d30','704032']))
            rect(x+1,y+4,1,gen.randrange(2,26),'472f2a')
        a[:12]*=.6
        a[-4:]*=.46
        put(key,a,(155,98,0))
    # Anodised rail stock has painted edge lights, longitudinal scoring and patina.
    for key,base,hi in [('iron','27303b','779197'),('steel','536576','b5bbab'),('brass','a36937','f4c885'),('copper','89432f','e79a63'),('red','943429','ec7542'),('amber','ce9566','ffdfa4'),('ink','10151f','272339'),('cargo','974335','df9262')]:
        a=panel(base)
        c=np.array(color(base))
        for j in range(630):
            rect(gen.randrange(220),gen.randrange(220),gen.randint(1,8),gen.randint(1,4),c*gen.uniform(.7,1.26))
        for j in range(22):
            x,y=gen.randint(0,215),gen.randrange(220)
            rect(x,y,gen.randrange(2,7),gen.randint(3,11),c*.65)
            rect(x,y,1,gen.randint(3,17),c*.69)
        for k in range(10):
            a[k]*=1.36-.035*k
            a[-k-1]*=.45+k*.04
        rect(0,0,220,3,hi)
        rect(0,0,2,220,hi)
        a[:,214:]*=.54
        put(key,a,(174,78,0) if key!='cargo' else (238,0,0))
    a=panel('111622')
    for y in range(220):
        c=(y//12+1)/19
        a[y]=[17+32*c,29+65*c,43+68*c]
        rect(214-y//2,y,8,1,'77949c')
        rect(198-y//2,y,3,1,'628593')
        rect(92-y//2,y,23,1,'3b5665')
    age(750,['3d505a','253a48','554347'])
    put('lit',a,(84,67,0))
    # Architecture-only plate and unused caution swatches. The machinery
    # atlas copies these at native pixel scale before adding its own plates.
    import foundry_art
    for key,layers in foundry_art.tiles():
        i=list(colors).index(key)
        y,x=i//8*256,i%8*256
        for layer,dest in zip(layers,(buf,packed)):
            assert layer.shape==(110,110,3)
            dest[y:y+256,x:x+256]=np.pad(layer.repeat(2,0).repeat(2,1),((18,18),(18,18),(0,0)),mode='edge')
    return buf,packed

def canvas(out):
    rng=random.Random(154)
    n=256
    for name,swatches in [('Ochre','533528 755037 916441 a87a4a b58b55 d2aa6c e5c082 526265'),('Oxide','47292c 6d3730 874637 9a573e b46d4b d38d5e f3c285 705944'),('Sage','323535 494e46 59614f 6c715b 7d8164 939778 dab781 9e5a38')]:
        palette=np.array([color(x) for x in swatches.split()],dtype='uint8')
        tile=np.zeros((n,n),dtype='uint8')
        for j in range(n):
            for i in range(n):
                x,y=i*math.tau/n,j*math.tau/n
                w=math.sin(7*x+1.2*math.sin(2*y))+.6*math.sin(16*x+math.cos(3*y))+.38*math.cos(3*x-5*y)+.26*math.sin(32*x+4*y)
                tile[j,i]=min(5,max(1,round(3.2+w*.87+rng.uniform(-.2,.2))))
        for _ in range(620):
            x,y=rng.randrange(n),rng.randrange(n)
            tile[y:y+1,x:x+rng.randrange(1,4)]=rng.choice([2,3,4,5])
        def seam(x):
            tile[:,x:x+4]=[1,2,4,1]
            for y in range(0,n,6):tile[y:y+3,x+2]=6
        for x in [14,78,142,206]: seam(x)
        tile[115:120]=1;tile[116:118]=4
        tile[121:124]=2
        for i in range(0,n,6):tile[119,i:i+3]=6
        for x,y,w,h in [(31,193,27,22),(165,64,18,23),(103,134,10,10),(225,218,16,16)]:
            tile[y:y+h+2,x:x+w+1]=0
            tile[y:y+h,x:x+w]=7
            for i in range(2,w-1,4):tile[[y+1,y+h-2],x+i:x+i+2]=6
            for j in range(3,h-1,4):tile[y+j:y+j+2,[x+1,x+w-2]]=5
        png(out/('T_CampCanvas_'+name+'.png'),palette[tile])
