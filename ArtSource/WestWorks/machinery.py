"""Surface atlas for the western machinery. Units for UV packing are texels.
The four vessels have independent full-circumference unwraps.
"""
import math
import numpy as np
from surfaces import png,uv as old_uv

regions={
 'v_red':(0,0,672,672),'v_green':(672,0,672,672),'v_dark':(1344,0,704,672),
 'cistern':(0,672,1024,352),'deck':(1024,672,1024,352),
 'yellow':(0,1024,512,384),'plate':(512,1024,512,384),'oxide':(1024,1024,512,384),'boiler':(1536,1024,512,384),
 'steel':(0,1408,512,128),'copper':(512,1408,512,128),'brass':(1024,1408,512,128),'iron':(1536,1408,512,128),
 'glass':(1024,1536,512,512),'cone':(1536,1536,512,512)}
palette={
 'v_red':'813831','v_green':'30595b','v_dark':'48414a','cistern':'365958','deck':'463c39',
 'yellow':'99612f','plate':'304e51','oxide':'803832','boiler':'424450',
 'steel':'627480','copper':'975239','brass':'b4864c','iron':'343c46',
 'glass':'273848','cone':'624039'}
def uv(t,u,v):
 if t not in regions:
  a,b=old_uv(t,u,v)
  return a*.5,b*.25
 x,y,w,h=regions[t]
 return (x+8.5+(w-17)*u)/2048,1-(y+8.5+(h-17)*(1-v))/2048

def panel(t,w,h,seed):
 # Two texels to one painted pixel. Noise is quantized into colour clusters.
 rg=np.random.default_rng(seed)
 y,x=np.indices((h,w))
 def field(a,b=None):
  b=b or a
  return rg.uniform(-1,1,((h+b-1)//b,(w+a-1)//a))[y//b,x//a]
 def rgb(s):return np.array(list(bytes.fromhex(s)),float)
 def levels(v,n=12):return np.round(n*v)/n
 big=field(31,40)*.17+field(12)*.24+field(7,6)*.25+field(4)*.18+field(2)*.11+field(1)*.13
 small=field(2)*.47+field(1)*.36+field(3,2)*.22
 patina=field(8,16)*.35+field(4,7)*.22+field(2,4)*.17+field(1)*.21
 streak=field(2,60)*.4+field(1,16)*.35+field(1,4)*.25
 drum=t in ('v_red','v_green','v_dark','cistern','cone')
 trim=t in ('steel','brass','copper','iron')
 n={'cistern':12,'cone':16,'v_red':8,'v_green':8,'v_dark':8,'deck':5}.get(t,1 if trim else 2)
 k=1 if trim or drum or t=='deck' else 2
 sx=x*n/w
 sy=y*k/h
 dx=np.abs(sx-np.round(sx))*w/n
 dy=np.abs(sy-np.round(sy))*h/k
 distance=np.minimum(dx,dy)
 c=rgb(palette[t])
 shade=1+levels(.21*big+.062*streak+.047*small,24)
 shade+=rg.uniform(-.084,.084,(k,n))[sy.astype(int),sx.astype(int)]
 shade*=.62+.38*np.minimum(1,np.floor(distance/2)/3)
 # Mineral residues sit below joints. Oil and oxide pool above the bottom lip.
 bands={'v_red':[.019,.142,.536,.90,.98],'v_green':[.022,.119,.537,.915,.99],
 'v_dark':[.03,.192,.549,.861,.98],'cistern':[.012,.272,.681,.947]}.get(t,[])
 seam=np.ones_like(shade)*500
 stain=np.zeros_like(shade)
 for q in bands:
  d=y-round(h*q)
  seam=np.minimum(seam,abs(d))
  stain+=np.clip(1-d/(5+12*(field(4,50)+1)),0,1)*(d>=0)
  shade*=.51+.49*np.minimum(1,np.floor(abs(d))/9)
 if drum:
  shade*=1-.25*np.maximum(0,(y/h-.71)/.29)
  shade+=levels(.061*np.cos(2*math.pi*sx)+.031*streak,26)
  shade-=np.maximum(0,stain)*(.178+.172*streak)
  # The large value shapes have to survive at the exploration camera's scale.
  u=x/w
  if t!='cone':
   sky=np.maximum(0,np.cos(2*math.pi*(u-.37)))
   reflected=np.maximum(0,np.cos(2*math.pi*(u-.82)))
   shade*=levels(.72+.55*sky**3+.34*reflected**4,12)
   shade+=levels(.34*sky**45+.11*reflected**52,15)
   shade*=.81+.19*np.minimum(1,seam/8)
   shade=levels(shade,16)
 if trim:
  shade+=levels(.25*np.exp(-((y/h-.2)/.12)**2)-.15*y/h,18)
 if t=='deck':
  d1=(x+y)%9
  d2=(x-y)%9
  shade+=np.where((d1<=1)&(d2<5),.40,np.where((d1==2)&(d2<5),-.28,0))
 if t=='glass':
  slope=(x+y*.57)/w
  shade=levels(.47+.67*(y/h)+.74*np.exp(-((slope-.62)/.077)**2)+.48*np.exp(-((slope-.79)/.022)**2)+.10*big+.048*streak,15)
  shade*=.48+.52*np.minimum(1,np.minimum.reduce((x,y,w-x,h-y))/14)
  shade[(slope>.716)&(slope<.725)]+=1.2
 im=c[None,None,:]*shade[:,:,None]
 rme=np.empty_like(im)
 rme[:,:,0]=np.clip((95 if t=='glass' else (123 if trim else 156))+big*27,50,210)
 rme[:,:,1]=37 if t=='glass' else (177 if trim else 87)
 rme[:,:,2]=0
 z=levels(big*.027+small*.017,41)
 def paint(mask,col,relief,R=185,M=83):
  im[mask]=rgb(col)
  z[mask]=relief
  rme[mask]=(R,M,0)
 if t!='glass':
  paint((dx<1.03)|(dy<.86),'151b24',-.52)
  edge=((x*n)%w/w*w/n<2.17)&(dx>=1.03)
  im[edge]=c*1.5+18
  z[edge]=.16
  edge=((y*k)%h/h*h/k<2.1)&(dy>=.86)
  im[edge]=c*1.46+19
  z[edge]=.14
  # Paired, shaded rivets. Vary the pitch independently of the number of panels.
  bx=np.minimum(abs(dx-4),abs(dx-w/n+4))
  bolts=np.minimum(np.hypot(bx,(y+6)%16-8),np.hypot((x+5)%16-8,dy-4))
  if trim:bolts=np.hypot((x+9)%30-15,y-h*.5)
  paint(bolts<2.2,'171922',-.15)
  paint(bolts<1.48,'727371',.28,130,174)
  paint((bolts<1.33)&(np.roll(bolts,1,axis=0)>1.45),'c6ae82',.38,110,185)
 if t=='cone':
  shade2=levels(.7+.28*y/h,15)
  im*=shade2[:,:,None]
 # Irregular edges on large chips, finer scratches and thin gravity streaks.
 attack=.76*patina+.24*small+.16*streak+.4*big+.36*(distance<4)+.28*(seam<9)+.19*stain
 if drum:
  attack+=.29*(streak>.18)*(seam<14)*np.maximum(0,patina+.5)
  # Worn enamel and unpainted seam edges take different light.
  rme[:,:,0]=np.where(dx<2.5,108,151)+levels(patina,6)*33
  rme[:,:,1]=np.where(dx<2.5,169,44)
 if t=='glass':attack=attack*.25+.36*(np.minimum.reduce((x,y,w-x,h-y))<6)
 if t=='deck':attack+=.08
 if trim:attack-=.11
 paint(attack>.61,'3c2929',-.08,222,29)
 paint(attack>.723,'704033',-.09,224,22)
 paint(attack>.84,'985035',-.12,218,17)
 paint(attack>.97,'b97045',-.14,223,19)
 paint((attack>.61)&(np.roll(attack,-1,axis=0)<.51)&(small>.0),'997354',.016,179,127)
 if t in ('v_green','cistern','brass','copper'):
  paint((patina<-.44)&((distance<8)|(seam<6)),'477664',.08,189,44)
  paint((patina<-.59)&((distance<8)|(seam<6)),'72947c',.11,200,25)
 if t=='glass':
  for i in range(4):
   for j in range(62):
    a=round(.67*w+j*[-.85,.35,.88,-.16][i]+math.sin(j*.6)*1.3)
    b=round(.38*h+j*[.52,.95,-.55,-1.22][i]+math.sin(j*.78))
    im[b,a]=[111,137,139] if j<38 else [24,26,31]
 # A bounded gradient keeps the rivets legible under raking light.
 gy,gx=np.gradient(z)
 v=np.stack((-gx*1.48,-gy*1.48,np.ones_like(z)),axis=2)
 normal=127.5+127.5*v/np.sqrt(np.sum(v*v,axis=2,keepdims=True))
 return [np.clip(np.rint(a),0,255).astype('uint8') for a in (im,rme,normal)]

def atlas(out,buf,packed):
 layers=[np.zeros((2048,2048,3),dtype='uint8') for _ in range(3)]
 layers[0][1536:2048,:1024]=buf[1::2,1::2]
 layers[1][1536:2048,:1024]=packed[1::2,1::2]
 layers[2][:]=(128,128,255)
 for i,(t,(x,y,w,h)) in enumerate(regions.items()):
  for dest,data in zip(layers,panel(t,w//2-8,h//2-8,7941+i)):
   dest[y:y+h,x:x+w]=np.pad(data.repeat(2,0).repeat(2,1),((8,8),(8,8),(0,0)),mode='edge')
 for a,tag in zip(layers,['','_RME','_N']):
  png(out/('T_WW_Machinery'+tag+'.png'),a)

