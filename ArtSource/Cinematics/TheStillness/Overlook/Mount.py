"""Build the Mount of Meditation in centimetres. XY horizontal, +Y toward the camera."""
import random, math, struct, json
from math import sin,cos,pi,sqrt,exp,atan2
from pathlib import Path
out=Path(__file__).parent
r=random.Random(63732); pick=r.choice;rand=r.uniform
def sat(x):return min(1,max(0,x))
def times(c,v):return tuple(min(255,max(0,round(i*v))) for i in c)
def mix(a,b,w):return tuple(x+(y-x)*w for x,y in zip(a,b))
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def scale(a,v):return tuple(i*v for i in a)
def unit(a):return scale(a,1/sqrt(sum(v*v for v in a)))
def cross(a,b):return a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]
meshes={}
def model(n,m):
 global surf
 surf=bytearray()
 meshes[n]=(m,surf)
def vert(a,c,uv=(0,0),aux=(0,0)):
 return struct.pack('<7f4B',*a,*uv,*aux,*times(c,1.),255)
def tri(a,b,c):surf.extend(a+c+b)
def quad(a,b,c,d):tri(a,b,c);tri(a,c,d)
def edge(x):return -141+.00049*(x-12)**2+8*sin(x*.024)+4*sin(x*.063)
def ground(x,y):
 v=sat((abs(x-20)-42)*.009+max(0,abs(y-5)-22)*.014)
 ripple=sin(x*.023+y*.019)*3.1+cos(y*.037-x*.016)*1.75+sin(x*.061+y*.093)*.82
 berm=14*exp(-((x+276)/146)**2-((y-42)/120)**2)+7*exp(-((x-304)/97)**2-((y-49)/102)**2)
 return -22.6+v*(ripple+berm+.017*y)-max(0,edge(x)-y)*2.94
def valley(x,y):
 return -785+190*sin(x*.0035-y*.002)+102*cos(y*.0067+x*.003)+.101*abs(x)+45*sin(x*.007-y*.0053)-.07*y
def shade(x,y):
 return 1.-.53*exp(-((x-20)/39)**2-((y-4)/11)**2)-.47*exp(-((x+255)/76)**2-((y-29)/32)**2)
def color(x,y):
 n=sin(.023*x+.04*y)+.81*sin(.017*x-.079*y)+.57*sin(.127*x+.044*y)
 c=mix((67,87,45),(175,173,68),sat(.52+n*.24))
 center=exp(-((x-23+.15*y)/56)**2-((y-6)/110)**2)
 c=mix(c,(198,164,100),sat(center*1.23-.15+n*.14))
 a=.73+.31*exp(-((x+.35*y)/201)**2)+.08*sin(x*.03+y*.042)
 return times(c,a*shade(x,y)*(1-.48*sat((edge(x)-y)/30)))
def grid(xs,ys,v):
 prev=[]
 for y in ys:
  row=[v(x,y) for x in xs]
  if prev:
   for i in range(1,len(row)):quad(prev[i-1],prev[i],row[i],row[i-1])
  prev=row
model('Summit','Hill')
grid(range(-550,551,10),range(-300,741,8),lambda x,y:vert((x,y,ground(x,y)),color(x,y),(x/80,y/80),(0,0)))
model('Valley','Hill')
grid(range(-3900,3901,78),range(-4820,0,70),lambda x,y:vert((x,y,valley(x,y)),(52,83,63),(x/80,y/80),(2,0)))
# Irregular chunks of schist with a thin moss rim
def rock(x,y,w,h,d,kind=0):
 z=ground(x,y)-h*.17
 a=rand(-.42,.42);co,si=cos(a),sin(a)
 cnt=r.randint(6,9)
 rim=[(cos(2*pi*i/cnt)*rand(.78,1.15),sin(2*pi*i/cnt)*rand(.81,1.09)) for i in range(cnt)]
 tone=rand(.74,1.16);last=[]
 for j,(q,v) in enumerate([(1.,-.47),(1,.43),(.76,.81),(.55,.99)]):
  row=[]
  for xx,yy in rim:
   dx=xx*w*q+rand(-.045,.045)*w+.06*w*j;dy=yy*d*q
   u=x+co*dx-si*dy;b=y+si*dx+co*dy
   point=(u,b,z+h*(v+rand(-.08,.08))+.1*dx)
   c=[(49,54,53),(83,79,67),(125,120,99),(151,150,103)][j]
   if kind and j>=2:c=[(75,80,48),(122,133,61)][j-2]
   row.append(vert(point,times(c,tone*rand(.88,1.09)),(u/80,b/80),(1,0)))
  if last:
   for i in range(cnt):quad(last[i-1],last[i],row[i],row[i-1])
  last=row
 for i in range(2,cnt):tri(row[0],row[i-1],row[i])
model('Lichen','Hill')
for x,y,w,h,d in [(-335,83,56,57,38),(-232,51,28,23,20),(-204,33,20,15,15),(-292,-4,30,21,26),(249,-30,29,25,30),(327,16,77,53,54),(263,28,49,23,36),(297,53,38,29,29),(372,90,76,69,57),(408,81,28,53,22),(-120,125,32,23,19),(179,108,26,15,27),(-220,195,63,36,56),(241,173,39,23,41)]:
 rock(x,y,w,h,d,1)
for i in range(122):
 x=rand(-396,400);y=rand(max(edge(x)+12,-106),310)
 if ((x-17)/77)**2+((y-14)/54)**2<1:continue
 a=rand(2,10);rock(x,y,a,a*rand(.31,.9),a*.8,i%3)
for x in range(-460,461,23):
 if abs(x)<64:continue
 rock(x,edge(x)+14,rand(14,29),rand(8,26),rand(15,27),1)
# Split chestnut rails and hammered pegs. A real mesh with individual chamfered posts.
def pole(p,q,w,d,col,k=0,n=8):
 e=unit(sub(q,p))
 u=unit(cross((0,0,1) if abs(e[2])<.8 else (0,1,0),e));v=cross(e,u)
 L=sqrt(sum(i*i for i in sub(q,p)))
 last=[]
 for j,(f,s) in enumerate([(0,.84),(.024,1),(.963,.98),(1,.76)]):
  row=[]
  for i in range(n+1):
   a=(i%n)*pi*2/n+pi/n
   t=cos(a)*1.08;h=sin(a)*1.08
   off=add(scale(u,t*w*s),scale(v,h*d*s))
   c=times(col,[.61,.89,1.03,1.23][j]*(.93+off[2]*.035+.067*t))
   row.append(vert(add(mix(p,q,f),off),c,(i*w*.77,f*L),(k,0)))
  if last:
   for i in range(n):quad(last[i],last[i+1],row[i+1],row[i])
  else:
   for i in range(2,n):tri(row[0],row[i],row[i-1])
  last=row
 for i in range(2,n):tri(row[0],row[i-1],row[i])
posts=[]
for name,xy in [('West',[(-354,8),(-302,-43),(-242,-78),(-174,-100),(-99,-103)]),('East',[(130,-104),(198,-94),(269,-71),(329,-34),(391,19)])]:
 model('Rail'+name,'Timber')
 prev=None
 for x,y in xy:
  z=ground(x,y)
  posts.append([x,y,z])
  H=rand(63,71)
  pole((x,y,z-14),(x+rand(-1,1),y,z+H),7.3,6.6,(134,84,54))
  pole((x,y,z+H-4.8),(x,y,z+H-1),7.56,6.87,(90,77,62),1)
  if prev:
   for level in (21,48):
    a=(prev[0],prev[1]+4,prev[2]+level);b=(x,y+4,z+level)
    pole(a,b,3.9,5.2,(151,100,61))
  for level in (21,48):
   pole((x,y+7,z+level),(x,y+10,z+level),1.55,1.55,(69,56,42),1,6)
  prev=(x,y,z)
# 2D cutouts planted on the 3D surface, never a single foreground painting.
def card(p,w,h,box,heel,wind,shade=1.,anchor=.5,mirror=False,lean=0):
 x,y,z=p;u,v,U,V=(a/512 for a in box)
 if mirror:u,U=U,u
 X=x-w*anchor;Z=z-heel;L=rand(0,25)
 def c(i,j):
  return vert((X+w*i+j*lean,y,Z+h*j),times((225,231,222),shade),(U if i else u,v if j else V),(wind*j,L))
 quad(c(0,0),c(0,1),c(1,1),c(1,0))
def tree(x,y,h,val=False):
 i=r.randrange(6);u=i*82+1
 z=valley(x,y) if val else ground(x,y)
 card((x,y,z),h*rand(.31,.426),h,(u,259,u+80,471),h*.075,rand(1.,4.),rand(.79,1.12),.5,r.random()<.21,rand(-4,4))
model('CedarHollow','Grove')
for i in range(2850):
 y=rand(-4080,-358);x=rand(-1,1)*(920-y)*.58
 h=rand(247,493)*(1-.21*exp(-((x+144)/477)**2))
 tree(x,y,h,True)
# Plant the facing slope a second row deep, to keep distant ridges from disappearing between trunks
for i in range(1140):
 y=rand(-4150,-860);x=rand(-1,1)*(920-y)*.32
 tree(x,y,rand(190,355),True)
model('PineRidge','Grove')
for x,y,h in [(-459,-93,464),(-399,-90,338),(-350,-120,357),(-280,-146,421),(-201,-176,373),(-156,-193,338),(-115,-195,231),(100,-203,278),(175,-185,339),(216,-163,285),(285,-145,394),(336,-111,320),(407,-83,421),(490,-60,498)]:
 tree(x,y,h)
for i in range(172):
 x=rand(-595,606);y=edge(x)-rand(76,150)
 a=sat(abs(x-30)/300)
 tree(x,y,rand(202,310)*(a*.28+.77))
model('OldOak','Grove')
card((-262,26,ground(-262,26)),396,360,(0,0,256,256),11,2.4,.97,.47)
model('Hedgerow','Grove')
def shrub(x,y,w):
 i=r.randrange(9);u=256+(i%3)*84;v=i//3*84
 card((x,y,ground(x,y)),w,w,(u,v,u+83,v+84),.1*w,rand(.65,1.4),rand(.77,1.04))
for x,y in [(-311,31),(-262,45),(-211,44),(-186,39),(-320,102),(-284,-14),(-124,-84),(-366,-13),(161,-91),(272,-18),(315,-4),(351,57),(225,38),(343,104),(-172,135),(175,160),(-254,200),(198,184)]:
 shrub(x,y,rand(45,89))
for i in range(54):
 x=pick([-1,1])*rand(115,416)
 y=rand(175,370);shrub(x,y,rand(51,116))
model('Breeze','Grove')
def tuft(x,y,w,i):
 u=i*51
 card((x,y,ground(x,y)),w,w*.8,(u,472,u+50,512),w*.114,rand(.47,1.6),shade(x,y)*rand(.91,1.18),.5,r.random()<.42)
for j in range(2290):
 x=rand(-424,425);y=rand(max(-137,edge(x)+1),346)
 if abs(x-20)<47 and abs(y-5)<18:continue
 if abs(x-20+.16*y)<46 and r.random()<.87:continue
 tuft(x,y,rand(12,34),r.randrange(5))
for x,y,z in posts:
 for j in range(7):tuft(x+rand(-11,11),y+rand(2,12),rand(12,26),r.randrange(5))
for X,Y in [(-68,26),(-104,35),(-160,-65),(-148,109),(-301,104),(-39,-83),(48,-97),(91,28),(153,-52),(196,78),(225,9),(175,113),(-189,175),(65,165),(-60,134),(130,211)]:
 k=pick([5,5,6,7,8,9]);w=rand(19,31)
 for i in range(r.randint(5,11)):tuft(X+rand(-29,29),Y+rand(-17,17),w*rand(.63,1.19),pick([k,k,k,5,9]))
model('HighCountry','Clouds')
def sky(x,z,u,v):return vert((x,-5330,z),(255,255,255),(u,v))
quad(sky(-4750,1220,0,0),sky(4750,1220,1,0),sky(4750,-3530,1,1),sky(-4750,-3530,0,1))
model('GodRays','Sun')
# Feathered shafts of light pass in front of the forest but behind the characters
for x,y,w,v,k in [(-217,-69,102,1.2,.18),(-157,-82,28,1.11,.12),(-90,-96,92,1.14,.31),(-57,-88,16,1.15,.17),(21,-104,34,1.18,.14),(103,-88,128,1.09,.26),(174,-116,22,1.13,.12),(253,-87,65,1.04,.15),(-375,-339,105,.96,.22),(-208,-388,208,1.06,.24),(276,-388,153,1.01,.17),(342,-342,28,1.14,.14),(-164,89,79,1.09,.15),(174,129,47,1.12,.11),(-304,120,24,1.03,.08)]:
 def ray(i,j):
  h=-34+j*435
  return vert((x+h*v+(i-.5)*w*(1-.49*j),y-j*54,h),(255,235,170),(i,j),(k,x))
 quad(ray(0,0),ray(0,1),ray(1,1),ray(1,0))
# Dust motes at changing depth, dimmer in the foreground.
for i in range(122):
 x=rand(-430,430);y=rand(-225,270);z=rand(3,244)
 if -41<x<72 and z<48:continue
 w=rand(.43,1.64)
 def mote(a,b):return vert((x+w*(a-.5),y,z+w*(b-.5)),(255,234,135),(a,b),(1.4+rand(0,.01),i))
 quad(mote(0,0),mote(0,1),mote(1,1),mote(1,0))
materials=['Hill','Timber','Clouds','Grove','Sun']
with (out/'build.txt').open('w') as f:
 for m in materials:f.write('Style '+m+'\n')
 for n,(m,data) in meshes.items():
  assert len(data)%96==0
  (out/(n+'.tri')).write_bytes(data)
  f.write(n+' '+m+'\n')
  print(n,len(data)//96)
(out/'posts.json').write_text(json.dumps(posts))

