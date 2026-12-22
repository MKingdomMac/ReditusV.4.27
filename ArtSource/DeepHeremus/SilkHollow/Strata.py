"""Procedural pixel-art shale channels for Silk Hollow. Run with numpy and Pillow."""
import numpy as np
from PIL import Image
from pathlib import Path

root=Path(__file__).resolve().parent
rng=np.random.default_rng(14239)
N=256
y,x=np.mgrid[0:N,0:N]
def noise(size,sy=None,u=x,v=y,period=N):
    nx,ny=period//size,period//(sy or size)
    data=rng.random((ny,nx))*2-1
    a,b=u/size,v/(sy or size)
    i,j=np.floor(a).astype(int),np.floor(b).astype(int)
    l,m=a-i,b-j
    l=l*l*(3-2*l)
    m=m*m*(3-2*m)
    def row(k):return data[k%ny,i%nx]*(1-l)+data[k%ny,(i+1)%nx]*l
    return row(j)*(1-m)+row(j+1)*m

def colors(t,swatches):
    lut=np.array([list(bytes.fromhex(h)) for h in swatches.split()])
    return lut[np.clip(t.astype(int),0,len(lut)-1)]
def emit(tag,base,h,ao,rough,gain):
    # Unreal / DirectX tangent-space normals. The V image index increases downwards.
    xg=(np.roll(h,1,1)-np.roll(h,-1,1))*gain
    yg=(np.roll(h,1,0)-np.roll(h,-1,0))*gain
    normal=np.stack([xg,yg,np.ones_like(h)],axis=-1)
    normal=127.5+127.5*normal/np.linalg.norm(normal,axis=-1,keepdims=True)
    orm=np.stack([ao,rough,np.zeros_like(h)],axis=-1)
    for suffix,data in [('',base),('_N',normal),('_ORM',orm)]:
        Image.fromarray(np.clip(data,0,255).round().astype('uint8')).save(root/('T_DH_Silk'+tag+suffix+'.png'))

def rock():
    # Warp the bedding before fracturing the individual shale beds into tilted facets.
    v=y+noise(32)*7+noise(8)*2.8+noise(2)*.94
    u=x+noise(16)*5+noise(4)*1.6
    bed=(v*18/256+noise(64)*1.4)%1
    crack=np.abs(noise(32,64,u,v))
    fleck=noise(1)
    h=noise(32,16,u,v)*.73+noise(8,4,u,v)*.42+noise(4,2,u,v)*.23+.16*fleck
    h+=np.minimum(bed*3,(1-bed)*1.25)-.29
    h-=.63*(crack<.046)+.82*(bed>.89)
    t=4.4+2.75*h+.62*(bed<.08)
    base=colors(t,'191721 24202c 312936 3d3440 4d444c 5d5257 706364 817571 948375 b8a389')
    moss=(noise(32)+.46*noise(8)+.33*noise(4)+.22*fleck>.94)&(h>-.36)
    base[moss]=colors(t[moss],'142026 22252b 263137 2c383b 384641 485c52 5d7260 798268 9b9978')
    emit('Shale',base,h,212+52*h,192+fleck*16+10*h,.32)
rock()

