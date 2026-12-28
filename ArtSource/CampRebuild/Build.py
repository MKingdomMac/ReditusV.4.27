"""Blender 4.5 kit for the standalone Rediit Camp panorama. Run with --background --python Build.py."""
from pathlib import Path
exec((Path(__file__).parent/'Model.py').read_text(encoding='utf-8-sig'))
# The ground below a tent is a shallow octagon. Front edge is local y=0.
start()
cream='ffdda1';rust='a44d2a';night='29202c';ruby='9b2632';blue='365670';stone='ac8062'
def rod(x,y,z,h,r,c,r2=None,g=0,n=10):bar((x,y,z),(x,y,z+h),r,c,n,r2,g)
def band(x,y,z,r,c,w=3,n=14):arc(x,y,z,r,c,w,0,pi*2,n,False)
def pin(x,y,z,c=gold):bar((x,y,z),(x,y-2,z),2,c)
def lantern(x,y,z,s=1):
 for h,w,r,c,f in [(0,5,11,iron,0),(4,20,8,'ffaf39',.85),(24,4,11,iron,0),(28,4,6,gold,0)]:
  rod(x,y,z+h*s,w*s,r*s,c,g=f)
 for a in [-1,1]:box(x+6*s*a,y-6*s,z+14*s,2*s,2*s,21*s,iron)
 arc(x,y,z+31*s,5*s,iron,2*s)
def border(x,y,z,w,h,c):
 for i in [-1,1]:
  box(x+i*w*.5,y,z,4,5,h,c);box(x,y,z+i*h*.5,w+4,5,4,c)
def gem(x,y,z,w,c):
 for j in (-1,1):
  for t in (-1,1):beam((x+w*j,y,z),(x,y,z+w*t),w*.16,c)
 box(x,y,z,w*.55,2,w*.55,c,tilt=pi/4)
def mat(x,y,z,w,d,c,trim):
 box(x,y,z,w,d,1.6,c)
 for sign in (-1,1):
  for edge in [4,9]:
   box(x+sign*(w/2-edge),y,z+.9,1.7,d-8,.6,trim)
   box(x,y+sign*(d/2-edge),z+.9,w-8,1.7,.6,trim)
  for i in range(int(w/5)):box(x-w/2+3+i*5,y+sign*(d/2+2),z,2,rand(4,10),1,trim)
 r=min(w,d)*.32
 for s in (-1,1):
  for t in (-1,1):beam((x+s*r,y,z+1.2),(x,y+t*r,z+1.2),2.3,trim,.55)
 box(x,y,z+1.2,r*.75,r*.75,.6,trim,pi/4)
 box(x,y,z+1.6,r*.45,r*.45,.4,c,pi/4)
def pelt(x,y,z,c,s=1):
 for j in range(-12,13):
  w=(34+abs(j)*2+rand(-6,6)-max(0,abs(j)-9)*10)*s
  box(x,y+j*4*s,z,2*w,4.1*s,.6,c)
  for side in (-1,1):box(x+side*w,y+j*4*s,z,rand(7,16)*s,4*s,.8,paint(c,1.38))
  for i in range(3):box(x+rand(-w,w),y+j*4*s,z+.45,rand(2,8)*s,3*s,.35,paint(c,rand(.68,1.25)))
def keg(x,y,z,r=22,h=48):
 rod(x,y,z,h*.5,r,wood,r*1.12)
 rod(x,y,z+h*.5,h*.5,r*1.12,wood,r)
 for k in [.1,.8]:rod(x,y,z+h*k,h*.10,r*1.09,iron)
 rod(x,y,z+h,1,r*.9,rim)
 for i in [-1,0,1]:box(x+i*r*.45,y,z+h+1,1,r*1.58,1,umber)
def counter(x,y,z,w,d,h=43):
 box(x,y,z+h-6,w,d,8,iron)
 for i in range(4):box(x,y+d*(i-1.5)/4,z+h,w+2,d/4-1,5,paint(rim,rand(.8,1.1)))
 for s in [-1,1]:
  for t in [-1,1]:
   xx=x+s*(w*.5-7);yy=y+t*(d*.5-7)
   box(xx,yy,z+h*.45,9,9,h*.9,wood);box(xx,yy,z+h-11,11,11,5,gold)
   box(xx,yy,z+h+2.7,3,3,.6,iron)
def bed(x,y,z,c):
 box(x,y,z+5,62,121,10,umber)
 for i in range(8):
  box(x,y+(i-3.5)*14,z+10,60,14,rand(8,13),paint(c,rand(.82,1.05)))
 for t in (-1,1):box(x+t*25,y,z+16,2,110,2,cream)
 box(x,y+38,z+17,49,24,12,'e1bf90');box(x,y+9,z+16,59,8,4,cream)
 bar((x-30,y-53,z+13),(x+30,y-53,z+13),11,c)
 for t in (-1,1):bar((x+t*28,y-53,z+13),(x+t*31,y-53,z+13),6,cream)
def flowers(x,y,z,s=1):
 rod(x,y,z,25*s,11*s,'945632',15*s);rod(x,y,z+22*s,5*s,17*s,rim)
 for i in range(14):
  p=(x+rand(-21,21)*s,y+rand(-19,19)*s,z+rand(33,60)*s)
  beam((x,y,z+26*s),p,2*s,'678044')
  box(*p,rand(5,11)*s,8*s,7*s,choice(['ee9535','fff197','f64f3a','ffcd44']),rand(0,3),.12)
def hearth(x,y,z,r):
 for i in range(15):
  a=i*2*pi/15
  box(x+r*cos(a),y+r*sin(a),z+r*.12,r*.34,r*.41,r*.26,choice(['ad7d5e','c39c73','754834','e3bc90']),a)
 rod(x,y,z+1,5,r*.85,'5f3434')
 for a in (.4,1.3,2.6):box(x,y,z+7,r*1.5,r*.27,9,iron,a)
 for i in range(16):
  a=i*2*pi/16
  rod(x+cos(a)*r*.44,y+sin(a)*r*.44,z+8,rand(.28,.7)*r,r*.15,choice(['ff651b','ffb118','ffdd6f']),.8,.86,5)
 for i in [-1,1]:beam((x+r*i*1.15,y,z),(x+r*i*.74,y,z+r*1.72),r*.09,coal)
 beam((x-r*.92,y,z+r*1.55),(x+r*.92,y,z+r*1.55),r*.1,iron)
 rod(x,y,z+r*.54,r*.42,r*.39,coal,r*.44)
 band(x,y,z+r*.95,r*.44,rim,r*.055)
 rod(x,y,z+r*.96,1,r*.38,'d76614',g=.24)
 arc(x,y,z+r*.94,r*.42,iron,r*.045);rod(x,y,z+r*1.31,r*.22,r*.04,iron)
def roof(x,y,z,w,d,h,c,rows):
 # Gabled slate roof. Each course has a separate highlight and staggered tile joints.
 for s in [-1,1]:
  a=math.atan2(h,d*.5)*s
  for j in range(rows):
   t=(j+.5)/rows;yy=y+s*t*d*.5;zz=z+h*(1-t)
   l=math.hypot(h,d*.5)/rows
   box(x,yy,zz,w,l+2,7,paint(c,rand(.84,1.12)),pitch=-a)
   box(x,yy+s*d*.23/rows,zz-h*.46/rows+4,w,3,2,paint(c,1.38))
   for i in range(int(w/28)):
    box(x-w*.5+10+28*i+12*(j%2),yy,zz+4,2,l,1,paint(c,.6),pitch=-a)
  box(x,y+s*d*.5,z,w+14,12,14,umber)
  for b in [-1,1]:beam((x+b*w*.5,y,z+h+6),(x+b*w*.5,y+s*d*.5,z+3),11,rim)
 bar((x-w*.5-8,y,z+h+4),(x+w*.5+8,y,z+h+4),9,iron)
def window(x,y,z,r,h,warm=True):
 c='ffb737' if warm else '558383'
 box(x,y,z+h/2,r*2,9,h,night)
 for i in range(-4,5):
  dx=i*r*.21;hh=h+math.sqrt(r*r-dx*dx)-2
  box(x+dx,y-5,z+hh/2,r*.22,4,hh,paint(c,rand(.8,1)),g=.46 if warm else .08)
 arc(x,y-7,z+h,r,umber,9,n=12);arc(x,y-7,z+h,r+6,gold,3,n=12)
 for t in [-1,0,1]:box(x+t*r,y-9,z+h*.5,6,10,h+(r if not t else 0),iron)
 box(x,y-12,z-4,r*2+27,23,9,rim)
 for hh in (h*.54,h):box(x,y-11,z+hh,r*2.2,7,5,iron)
def banner(x,y,z,c,w=52):
 box(x,y,z,w,5,w*2,c)
 for s in (-1,1):
  box(x+s*(w/2-4),y-4,z,2,2,w*2,cream)
  beam((x+s*w*.5,y,z-w),(x,y,z-w*1.32),5,gold)
  face([(x+s*w*.5,y,z-w),(x,y,z-w*1.32),(x,y,z-w+.5)],c)
 gem(x,y-5,z,w*.34,cream)
 for i in [-1,1]:box(x,y-4,z+i*w*.61,2,3,w*.4,gold)
 box(x,y,z+w,w+21,9,8,rim)

# Woven roof panels with contrasting stitched borders. The two layers share a door origin.
hues=[('Saffron','d68c3e','8b3825'),('Rose','b13e38','702033'),('Juniper','79815a','894829'),('Ivory','dcb684','a64030')]
def ringpoint(i,r=1,z=0):
 a=(i-.5)*pi/6
 return V((415*r*sin(a),323-334*r*cos(a),z))
for num,(label,c,accent) in enumerate(hues):
 tip=[361,392,332,352][num]
 for i in range(12):
  a,b=ringpoint(i),ringpoint(i+1)
  p,q=ringpoint(i,.87,173),ringpoint(i+1,.87,173)
  if i:
   for j in range(4):
    f=j/4;t=(j+1)/4
    aa,bb=a.lerp(b,f),a.lerp(b,t);pp,qq=p.lerp(q,f),p.lerp(q,t)
    for l,h,col in [(0,.14,accent),(.14,.18,cream),(.18,.91,c),(.91,1,accent)]:
     face([aa.lerp(pp,l),bb.lerp(qq,l),bb.lerp(qq,h),aa.lerp(pp,h)],paint(col,rand(.78,1.04)))
   beam(a,p,7,umber)
  r1,r2=ringpoint(i,.94,171),ringpoint(i+1,.94,171)
  for j in range(6):
   f,t=j/6,(j+1)/6
   def rp(v,u):
    low=r1.lerp(r2,v);top=ringpoint(i,.055,tip).lerp(ringpoint(i+1,.055,tip),v)
    return low.lerp(top,u)-Z*(abs(sin(v*pi))*11*(1-u)+sin(pi*u)*17)
   for l,h,col in [(0,.045,cream),(.045,.18,accent),(.18,.2,cream),(.2,.52,c),(.52,.84,c),(.84,1,accent)]:
    face([rp(f,l),rp(t,l),rp(t,h),rp(f,h)],paint(col,rand(.85,1.12)))
   if j%2==0:face([rp(f,.055)+Z,rp(t,.055)+Z,rp(f+.09,.16)+Z*2],cream)
   beam(rp(f,0),rp(t,0),4,cream)
   if j!=0:beam(rp(f,0),rp(f,0)-Z*rand(9,19),2,cream)
  for l,h in [(0,.2),(.2,.52),(.52,.84),(.84,1)]:beam(rp(0,l)+Z*2,rp(0,h)+Z*2,4,paint(accent,.78))
  if i%2==1:
   stake=ringpoint(i,1.11,4)
   beam(stake,p,3,'deba7a');rod(*stake,30,4,umber)
 rod(0,323,tip-5,11,34,iron)
 rod(0,323,tip,47,10,rim,4);rod(0,323,tip+43,10,9,gold)
 rod(212,426,155,175,11,iron);rod(212,426,313,10,16,rim);rod(212,426,335,9,23,coal,10)
 for sign in [-1,1]:
  x=sign*92
  rod(x,32,0,187,7,umber)
  for z in [16,139,165,179]:rod(x,32,z,6,9,gold)
  # Laced door curtains folded away from the threshold.
  for j in range(4):
   xx=sign*(33+16*j)
   beam((xx,13,157),(sign*(89+j*4),-3,16),16,paint(accent,1+.12*j),8)
  lantern(sign*102,-5,87,1.1)
 beam((-112,19,159),(112,19,159),10,iron)
 gem(0,1,207,24,cream)
 emit('Canvas'+label)
# Packed earth, reed strips, tied poles and lowered canvas skirt, independent of the roof.
plate([tuple(ringpoint(i)[:2]) for i in range(12)],-7,13,'925334')
for i in range(230):
 x,y=rand(-377,377),rand(21,629)
 if x*x/410**2+(y-322)**2/330**2>.88:continue
 box(x,y,6.16,choice([3,6,11,16]),rand(2,7),.5,choice(['73432f','a36338','b77546','82432e']),choice([0,.25,-.25]))
for i in range(1,12):
 a,b=ringpoint(i),ringpoint(i+1)
 high=max(18,min(178,(a.y-190)*.6));other=max(18,min(178,(b.y-190)*.6))
 face([a,b,b+Z*other,a+Z*high],'985832')
 beam(a+Z*high,b+Z*other,6,rim);beam(a+Z*13,b+Z*13,11,umber)
 rod(*a,high+10,7,wood)
 for z in [high-4,high]:rod(a.x,a.y,z,2,8,gold)
 mid=(a+b)/2
 hull(*mid.xy,65,(a-b).length+3,13,133,atan2(b.y-a.y,b.x-a.x))
 if high>105:
  for t in [.2,.4,.6,.8]:
   beam(a.lerp(b,t)+Z*10,a.lerp(b,t)+Z*(high*.8),3,'c38a4d')
hull(0,324,1,630,550,9)
mat(0,7,7,148,96,ruby,'f3c88a')
pelt(-185,232,7,'a76e47',1.33)
keg(302,204,6)
emit('Lining')
# Variation kits keep the central aisle open for the existing families and dialogue markers.
for n,label in enumerate(['Workshop','Flowers','Tracker','Family','Mender','Hearth']):
 c=hues[n%4][2]
 mat(100,283,7,152,120,c,cream)
 lantern(247,503,54,1.12)
 if n in [0,3]:
  for j in range(3 if n==0 else 4):bed(-222+65*j,500,6,[ruby,blue,'c8833c','748654'][j])
  counter(218,503,6,164,65)
  if n==0:
   for j in range(3):
    rod(50+j*48,275,9,11,14,wood,19);rod(50+j*48,275,20,1,16,'df9230')
    for i in range(7):box(50+j*48+rand(-10,10),275+rand(-9,9),21,4,4,2,'ffcc56')
   for i in range(4):
    rod(150+18*i,491,52,3,7,iron);rod(150+18*i,491,55,2,4,gold)
  else:
   for i in range(12):
    x=-288+i*50;h=148+abs(i-5.5)*5
    beam((x,541,h),(x+50,541,148+abs(i-4.5)*5),2,gold)
    face([(x,540,h),(x+43,540,h),(x+21,540,h-30)],choice([ruby,blue,cream,gold]))
   for x in [163,204]:
    box(x,488,69,24,12,16,gold);box(x+9,488,82,10,10,17,rim)
    for t in [-8,8]:box(x+t,488,57,4,6,12,iron)
 else:
  counter(210,498,6,185,62)
  pelt(-44,455,7,'d3a26a')
  if n==1:
   for x in [-245,-164,143]:flowers(x,458,7,1.35)
   border(204,524,99,60,86,gold);box(204,526,99,60,3,86,'847e82')
   for j in [-1,1]:box(204+j*18,478,54,34,26,3,cream,j*.12)
   flowers(145,515,54,.87)
  if n==2:
   # Mounted boar and hide
   box(0,626,113,78,13,89,umber,tilt=.15)
   box(0,612,116,54,30,56,'754327')
   box(0,591,108,38,21,26,'a56c4b')
   for s in [-1,1]:
    box(s*8,579,109,6,3,7,night);box(s*16,594,127,6,5,5,coal)
    box(s*26,616,144,17,13,27,wood,tilt=s*.62)
    rod(s*20,587,92,23,6,cream,1)
   for i in range(7):box(-160+i*14,527,80,15,7,rand(83,134),paint('b07a51',rand(.77,1.05)))
  if n==4:
   for i in range(6):bar((138,495,58+i*9),(220,495,58+i*9),6,choice([cream,blue,ruby,gold]))
   for i in [-1,1]:rod(-209+65*i,487,8,122,4,wood)
   for i in range(16):box(-267+i*8,488,76,6,3,88,choice([cream,rim,'ce9642']))
  if n==5:
   for x in [155,192,225]:rod(x,500,53,29,15,rust,9)
   keg(-222,473,6);keg(-162,504,6,29,66)
 emit(label)
hearth(0,0,0,38);emit('Cookpot')
hearth(0,0,0,84)
for i in range(18):
 a=pi*2*i/18
 box(111*cos(a),111*sin(a),7,16,37,14,choice([stone,'8c5c3a','ae7747']),a)
hull(0,0,42,145,142,97)
emit('Commons')

# TileMapRuntime uses cube centres at multiples of 100 cm plus a half cell.
for name,c in [('Ochre','b57748'),('Worn','be8152'),('Dust','ba7c4f'),('Moss','778044'),('Plaza','b08460')]:
 box(0,0,47.6,100,100,4,c)
 if name=='Plaza':
  for j in range(4):
   for i in range(3):box(-33+i*33,-37+j*25,49.6,32,24,1,paint(c,rand(.77,1.16)))
 else:
  for i in range(55):
   x=rand(-46,46);y=rand(-47,47)
   box(x,y,49.8+rand(0,.24),rand(2,12),rand(2,6),.5,paint(c,rand(.59,1.36)),choice([0,0,.3]))
  if name in ['Worn','Moss']:
   for j in range(7):
    x,y=rand(-42,42),rand(-43,43)
    box(x,y,50.1,14,9,1,paint(c,.59),.2);box(x,y,50.6,12,7,1,paint(c,1.3),.2)
 emit('Tile'+name)
for name,shade in [('Ashlar','b27e59'),('OchreRock','8d4d3b')]:
 box(0,0,-2,98,98,96,'513236')
 for j in range(4):
  for i in range(2):
   for k in range(2):box(-25+i*50,-25+k*50,-37.5+j*25,49,49,23.5,paint(shade,rand(.74,1.18)))
 for i in range(3):box(-33+33*i,0,48,32,100,4,paint(shade,rand(1.1,1.32)))
 hull(0,0,0,100,100,100)
 emit('Tile'+name)
# Two tile runs per 100cm rise. Continuous collision planes below the visible treads.
for j in range(2):
 for i in range(5):
  h=j*50+i*10+10
  box(0,-40+20*i,-50+h/2,100,20,h,'8c5945')
  box(0,-41+20*i,-52+h,100,22,4,'d4a079')
  box(0,-51+20*i,-52+h,99,3,4,'f4c08c')
 hull(0,0,-26+50*j,100,113,11,0,math.atan(.5))
 emit('TileRise'+str(j))
# Low garden verge, tumblegrass, small red wildflowers
for n in range(2):
 for j in range(10):
  x,y=rand(-65,65),rand(-29,29)
  for i in range(6):
   beam((x,y,0),(x+rand(-11,11),y+rand(-9,9),rand(7,28)),rand(2,6),choice(['546032','898334','bf8739','eeb650']))
  if j%2:box(x,y,24,6,6,8,choice(['ffdc64','ec5430','fff1c2']))
 emit('Brush'+str(n))

def blocks(x,y,z,w,h,c,n=12,d=24):
 row=int(w/n)
 for j in range(h):
  for i in range(n+(j%2)):
   a=max(-w/2,(i-(j%2)*.5)*row-w/2)
   b=min(w/2,(i+1-(j%2)*.5)*row-w/2)
   box(x+(a+b)/2,y,z+10+20*j,b-a-1.6,d,19,paint(c,rand(.74,1.19)))
def archdoor(x,y,w,h):
 r=w/2
 for i in range(12):
  xx=r*(i-5.5)/6;hh=h+math.sqrt(r*r-xx*xx)
  box(x+xx,y,hh*.5,w/12-1,14,hh,paint(wood,rand(.86,1.21)))
 for s in [-1,1]:
  box(x+s*(r+8),y,h*.5,15,22,h,iron)
  for j in range(6):box(x+s*(r+18),y-3,(j+.5)*h/6,17,26,h/6-2,stone)
  for z in [.27*h,.92*h]:
   box(x+s*r*.55,y-10,z,r*.85,6,6,iron);pin(x+s*r*.32,y-13,z)
  arc(x+s*12,y-13,h*.48,7,gold,3,0,2*pi,10)
 arc(x,y-6,h,r+5,iron,13)
 for j in range(13):arc(x,y-3,h,r+19,paint('deaa70',rand(.83,1.14)),19,(j+.03)*pi/13,(j+.97)*pi/13,1)
 box(x,y-6,h+r+20,21,29,28,cream)
def finial(x,y,z):
 rod(x,y,z,37,6,rim);rod(x,y,z+26,16,10,gold,2)
# Council house. South elevation faces the existing two-way door.
box(0,266,159,898,510,318,'c5915d')
blocks(0,8,0,900,4,stone,20)
hull(0,269,149,899,512,313)
for i in range(31):
 x=-420+28*i
 box(x,9,202,27,7,240,paint('e1af76',rand(.85,1.09)))
for h in [73,163,178,309,325]:
 box(0,261,h,928,565,12,iron)
 box(0,-22,h+5,932,7,4,rim)
for x in [-445,-249,-124,0,124,249,445]:
 box(x,0,242,13,32,140,umber);box(x,-18,242,4,5,144,rim)
 if x:box(x,-4,84,16,37,164,wood)
for s in [-1,1]:
 x=s*295
 box(x,0,174,221,97,304,'dca671')
 for b in [-1,1]:
  xx=x+b*113
  box(xx,-47,165,18,19,322,umber)
  beam((xx,-50,164),(xx-b*57,-50,105),13,wood)
  beam((xx,-50,315),(x,-50,418),14,iron)
  box(xx,-46,22,28,26,44,stone)
 face([(x-111,-48,309),(x+111,-48,309),(x,-48,418)],'d7aa7c')
 for j in range(-3,4):box(x+29*j,-55,307+(4-abs(j))*12,7,8,24*(4-abs(j)),wood)
 for side in [-1,1]:
  for i in range(9):
   xx=x+side*(i+.5)*15;zz=440-(i+.5)*13
   box(xx,101,zz,22,387,9,paint(blue,rand(.8,1.16)),tilt=side*.71)
   box(xx,-91,zz,21,16,15,rim,tilt=side*.71)
   for t in range(7):box(xx,-70+30*t,zz+7,19,3,2,'6f8790',tilt=side*.71)
 for z in [14,161,175,307]:box(x,-56,z,242,20,12,umber)
 for z in [50,204]:
  for b in [-1,1]:window(x+b*41,-53,z,27,57)
 for j in range(5):flowers(x+(j-2)*33,-91,174,.73)
 box(x,-91,178,193,48,31,wood)
 for z in (166,188):box(x,-115,z,198,5,6,gold)
 banner(s*148,-31,188,'922538',58)
 lantern(s*94,-45,79,1.4)
 flowers(s*182,-98,0,1.4);flowers(s*416,-85,0,1.8)
 finial(x,-95,431);finial(s*480,261,467)
roof(0,256,330,956,602,150,blue,14)
archdoor(0,-14,125,83)
window(0,-16,183,39,77)
for s in [-1,1]:window(s*85,-14,197,17,59)
box(0,-75,173,245,124,13,wood)
for i in range(-7,8):box(16*i,-133,209,7,6,65,umber)
for z in (182,238):box(0,-134,z,257,13,9,rim)
banner(0,-142,208,ruby,39)
for i in [-1,1]:finial(119*i,-132,238)
emit('Priory')
# Shingled outhouse with crescent vent.
for i in range(11):box((i-5)*15,75,83,14.5,149,166,paint(wood,rand(.81,1.24)))
for t in [-1,1]:box(t*81,2,88,13,15,176,iron)
roof(0,70,167,194,196,56,blue,5)
box(0,-5,73,90,10,147,rim)
for i in range(7):box((i-3)*12,-11,74,11,6,136,paint(wood,rand(.85,1.12)))
for z in [18,134]:box(0,-15,z,85,5,10,iron)
rod(39,-17,66,9,5,gold)
arc(0,-17,99,12,night,7,.3*pi,1.75*pi,10)
hull(0,75,79,162,150,158)
emit('Privy')
# Two wells. Different roof colour distinguishes public and private water.
for j in [0,1]:
 for i in range(14):
  a=2*pi*i/14
  for k in range(4):
   t=a+.22*(k%2)
   box(62*cos(t),62*sin(t),8+k*14,20,27,13,paint(stone if k<3 else 'd8aa76',rand(.75,1.09)),t)
 rod(0,0,31,4,54,'3d958d',g=.17)
 for s in [-1,1]:
  box(70*s,0,95,13,14,190,umber);box(s*70,0,62,18,21,14,rim)
  beam((s*70,0,110),(s*70,44,148),9,wood)
 bar((-86,0,112),(94,0,112),8,wood)
 bar((-12,0,112),(18,0,112),14,cream)
 box(93,0,97,7,8,36,iron);bar((90,0,82),(113,0,82),6,rim)
 rod(0,-10,56,58,2,cream);rod(0,-10,41,28,16,wood,21)
 roof(0,0,158,197,141,44,blue if j else rust,5)
 hull(0,0,41,116,109,82)
 emit('GardenWell' if j else 'Well')
# Pressurised supply pipe. Painterly russet enamel and bronze flanges.
for p,q in [((0,0,23),(0,-724,23)),((0,-724,23),(621,-724,23)),((621,-724,23),(621,-854,23))]:
 bar(p,q,14,'bc592e',12)
 for i in range(0,int((V(q)-V(p)).length)+1,118):
  a=(V(q)-V(p)).normalized();v=V(p)+a*i
  bar(v-a*7,v+a*7,20,iron);bar(v-a*4,v+a*3,21,gold)
for x,y in [(0,-724),(621,-724)]:
 rod(x,y,4,38,23,wood);rod(x,y,36,12,18,gold)
emit('Pipe')
# Recessed panels for the two interior storeys, aged patterned red runners, furniture accents.
for j in [0,1]:
 for i in range(42):
  x=14+i*27
  box(x,0,51,26,8,103,paint('915238' if j else 'b97b50',rand(.78,1.04)))
  if i%5==0:box(x,-6,56,9,9,111,umber)
 for z in (5,28,101):box(567,-9,z,1134,8,6,iron)
 for x in [80,365,590,831,1022]:
  window(x,-10,32,22,43)
 for x in [209,477,738,933]:
  banner(x,-17,65,ruby if j else blue,31)
  lantern(x,-17,11,.87)
 if j:
  mat(887,-250,1,251,323,ruby,'e6a152')
  mat(416,-250,1,410,102,blue,gold)
 else:
  mat(315,-257,1,143,343,ruby,cream)
  mat(870,-249,1,397,190,ruby,gold)
 emit('Quarters' if j else 'Reception')

# The live tower door and the summit arrival are about 23m apart vertically.
def scaffold(x,y):
 for a in [-1,1]:
  for b in [-1,1]:box(x+a*93,y+b*87,471,17,16,941,wood)
  for j in range(5):
   z=j*180+39
   for k in range(7):box(x,y+(k-3)*28,z,223,27,10,paint(rim,rand(.7,1.07)))
   beam((x-92*a,y-92,z+2),(x+92*a,y-92,z+175),11,umber)
   box(x,y-92,z+169,202,11,11,wood)
   for t in [0,1]:box(x+a*93,y-91,z+14*t,20,21,6,gold)
 box(x+88,y,931,427,19,19,umber)
 beam((x+92,y,804),(x+210,y,931),14,rim)
 rod(x+275,y,536,390,3,iron)
 box(x+275,y,516,78,61,56,rim)
 for i in [-30,0,30]:box(x+275+i,y,516,6,64,62,iron)
# Facade at local y=0. Return floor above is kept clear.
box(0,370,890,832,730,1780,'6c4736')
for j in range(56):
 for i in range(12+(j%2)):
  a=max(-420,(i-(j%2)*.5)*70-420)
  b=min(420,(i+1-(j%2)*.5)*70-420)
  box((a+b)*.5,1,16+32*j,b-a-1,24,30,paint('ba8968',rand(.73,1.19)))
for s in [-1,1]:
 for i in range(51):
  box(s*390,359,18+i*35,97,794,34,paint('96644e',rand(.74,1.22)))
 for x in [s*271,s*128]:
  for z in [75,509,1391]:window(x,-16,z,39,183)
 for z in [41,405,830,1295,1737]:
  box(0,358,z,923,825,24,wood);box(0,355,z+16,952,844,11,stone)
 for j in range(4):box(s*437,48+202*j,1820,77,100,96,stone)
 banner(s*293,-17,1061,ruby,104)
 lantern(s*140,-39,96,2.2)
archdoor(0,-30,157,142)
for i in range(8):box((i-3.5)*120,725,1820,67,73,106,stone)
# Rose medallion
bar((0,-20,1065),(0,-48,1065),182,cream,32)
for r,c in [(184,iron),(169,gold),(155,umber)]:arc(0,-51,1065,r,c,11,0,2*pi,32)
for i in range(5):
 a=i*2*pi/5+pi*.5
 x,z=61*cos(a),1109+58*sin(a)
 bar((x,-53,z),(x,-57,z),43,'671f27',12)
 arc(x,-59,z,32,ruby,6,0,2*pi,12)
bar((0,-61,1109),(0,-66,1109),41,iron,12)
gem(0,-68,1109,24,gold)
box(0,-57,993,11,9,95,iron)
for s in [-1,1]:beam((0,-57,968),(s*68,-57,1016),19,iron)
hull(0,367,881,836,728,1762)
scaffold(531,163)
emit('RoseTower')
# Collapsed cut in the rock. The mine rails continue east from the original track.
for s in [-1,1]:
 for j in range(6):
  for k in range(3):
   x=s*(139+62*k+rand(-14,14));h=rand(230,393)-k*54
   rod(x,50+j*52,-45,h+45,rand(45,69),choice(['a46241','814630','8d4e3a']),rand(32,69),0,6)
 box(s*111,0,116,28,48,240,wood)
 for z in [31,60,200,225]:box(s*111,0,z,32,56,9,iron)
 beam((s*110,-12,123),(s*13,-12,223),21,wood)
 lantern(146*s,-30,99,1.34)
 hull(s*188,152,117,178,366,263)
for y in [0,79,162,249]:
 box(0,y,224,330,33,30,rim)
 for s in [-1,1]:box(102*s,y,113,22,24,225,wood)
for j in range(5):box(0,160,247+27*j,440-j*57,361,26,paint('9c5a3c',rand(.7,1.15)))
box(0,273,105,250,9,218,night);hull(0,273,105,250,9,218)
for j in range(13):box(0,-117+j*30,2,120,12,5,wood)
for s in [-1,1]:box(s*34,62,8,7,389,8,iron)
emit('Mine')
# Ruined houses. Selective brick loss breaks the stepped skyline.
for j,(label,w,d) in enumerate([('Drones',641,584),('Cistern',693,1216),('Widow',627,865),('Masons',701,554)]):
 tint=['90422f','ab5636','955038','ae6443'][j]
 box(0,d*.5,-1,w,d,10,'563535')
 for i in range(12):
  for k in range(int(d//40)):
   box((i-5.5)*w/12,k*40+20,4,w/12-1,39,2,paint('ae7550',rand(.65,1.19)))
 for i in range(17):
  x=(i-8)*w/17
  h=int(11+rand(-2,2)+4*math.sin(.35*i+j))
  for k in range(h):box(x,d,11+22*k,w/17-1,24,21,paint(tint,rand(.68,1.18)))
  box(x,d,22*h,w/17,29,6,stone)
  if i%3==0:box(x,d-14,73,31,5,133,'c6976b')
 for s in [-1,1]:
  for k in range(int(d//44)+1):
   h=max(1,int(9*k/(d/44)+rand(-2,3)))
   for i in range(h):box(s*w*.5,k*44,11+i*22,22,43,21,paint(tint,rand(.7,1.1)))
   box(s*w*.5,k*44,h*22,28,44,6,stone)
  hull(s*w*.5,d*.5,66,22,d,160)
  hull(s*(w/4+49),0,65,w/2-98,23,152)
 hull(0,d,78,w,24,161)
 for x in [-w*.43,w*.43]:
  box(x,d-15,118,19,31,236,iron)
  lantern(x,d-41,129,1.24)
 if j in (0,2,3):
  window(0,d-16,55,124,86,False)
  for i in range(-2,3):box(i*36,d-28,126,5,5,151,iron)
  for i in range(3):box(0,d-29,120+39*i,211,5,4,iron)
 if j==1:
  x,y=-123,d-242
  rod(x,y,5,93,102,wood)
  for z in (12,54,93):rod(x,y,z,8,106,iron)
  rod(x,y,99,3,96,'47b8af',g=.18);band(x,y,104,102,gold,6)
  for s in range(21):
   a=2*pi*s/21;box(x+102*cos(a),y+102*sin(a),54,4,4,76,rim)
  for i in range(3):keg(242,d-166-i*65,6,26,61)
  mat(72,d-474,6,185,162,ruby,cream)
 if j==0:
  mat(-26,228,6,171,111,blue,gold)
  for i in range(6):box(-246+26*i,d-29,147,17,12,8,choice([verd,rim,cream]))
 if j==2:
  pelt(89,350,6,'c18454',1.75)
  flowers(222,275,6,1.7);flowers(246,198,6)
  mat(-47,222,6,147,90,ruby,cream)
 if j==3:
  bed(-141,359,5,ruby);bed(-219,359,5,blue)
  hearth(144,248,6,37);counter(184,409,6,140,61);keg(263,164,6)
  pelt(-22,220,6,'a47350',1.38)
 emit(label+'Room')
 # broken roof and wall with salvaged textile patch
 for s in [-1,1]:
  x=s*(w/4+49)
  blocks(x,0,0,w/2-98,9,tint,5)
  box(x,-13,94,w/2-107,4,131,'be895e')
  window(x,-19,55,41,54,False)
  for i in range(3):box(x,-32,66+21*i,114,8,15,wood,tilt=.14*(-1)**i)
  box(99*s,0,102,16,35,207,umber)
 box(0,-1,193,w+52,55,23,wood)
 # Awnings belong to each shell, so the repair work lifts away at its own threshold.
 savedstate=rng.getstate()
 for i in range(23):
  x=(i-11)*w/22
  if j==0:
   length=d*(.22+.28*abs(i-11)/11+rand(-.04,.04))
   colour=choice(['5d6269','775245','59656a','906246'])
  elif j==1:
   length=d*(.24+.25*(i/22)**2+rand(-.03,.03))
   colour=choice(['a17642','805035','89513a'])
  elif j==2:
   length=d*(.89 if i>=10 else .32)+rand(-15,15)
   colour='8e2837' if i>=10 else '78493a'
  else:
   length=d*(.82 if i<14 else .58)+rand(-19,19)
   colour=choice(['8b6957','846758','5e646a','675651']) if i<14 else 'b4854b'
  box(x,length*.5-21,222+length*.036,34,length,9,paint(colour,rand(.77,1.24)),pitch=.072)
  box(x-14,length*.5-21,227+length*.036,3,length,5,paint(colour,1.3),pitch=.072)
  box(x,-17,201,5,37,8,rim)
 for s in [-1,1]:
  beam((s*258,-25,172),(s*306,138,258),10,wood)
  for h in range(5):
   box(s*(w*.5+29),12,13+23*h,rand(60,96),59,22,paint(tint,rand(.72,1.22)))
 if j==2:
  for i in range(12):
   x=11+34*i
   box(x,210,258-(i*.9)**1.65,37,532,7,paint(ruby,rand(.7,1.32)),tilt=.13,pitch=.13)
   box(x,-53,207,35,6,rand(17,35),ruby)
  rod(375,-41,0,202,6,wood)
  lantern(359,-55,129,1.37)
  flowers(221,-68,2,1.3)
 if j==3:
  for i in range(10):
   box(-234,26,222+19*i,64,66,18,paint(tint,rand(.72,1.18)))
  box(-234,26,412,85,79,17,stone)
  keg(-202,-40,0,31,70);keg(-269,-48,0)
  for i in range(8):
   box(i*30-46,-55,167,27,96,7,paint('c89255',rand(.8,1.24)),pitch=.23)
 rng.setstate(savedstate)
 # Keep subsequent model seeds stable.
 for i in range(23):rand(.7,1.21)
 for i in range(5):box((i-2)*45,-28,188,44,8,rand(19,55),paint([blue,'947050',ruby,'a88d53'][j],rand(.8,1.16)))

 lantern(-108,-43,97,1.3);keg(99,-38,2)
 emit(label+'Front')

# Garden flowers and the stair standards.
for i in range(38):
 x,y=rand(-92,92),rand(-24,24);z=rand(14,38)
 box(x,y,z/2,rand(5,15),rand(4,13),z,choice(['879840','597038','6e8b3d','3a5632']),rand(0,3))
 for side in [-1,1]:box(x+side*4,y,z,7,6,6,choice(['e46133','ffeaa3','ffd137','ffe6ad','d94926']),g=.07)
 box(x,y,z+3,5,6,5,gold)
box(0,-29,4,197,10,12,wood)
emit('Marigolds')
blocks(0,0,0,86,3,stone,2,65)
box(0,0,65,97,78,12,iron);box(0,0,73,102,82,5,gold)
rod(0,0,75,32,23,iron,34)
for i in range(9):rod(rand(-19,19),rand(-14,14),104,rand(21,58),10,choice(['ff871b','ffcc37','ffe787']),.2,.92,5)
banner(0,-43,-12,ruby,61)
emit('WatchFire')
# Woven pennants and warm hanging lights between turned timber columns.
for x in [-230,230]:
 box(x,0,100,18,18,205,wood);finial(x,0,202)
 for z in [7,31,169,191]:box(x,0,z,24,24,8,iron)
 lantern(x,-18,104,1.16)
for j in range(16):
 x=-230+28.75*j;z=145+45*(x/230)**2
 beam((x,0,z),(x+28.75,0,145+45*((x+28.75)/230)**2),2.4,umber)
 face([(x,0,z),(x+27,0,z),(x+14,0,z-37)],choice([ruby,'f39d4d',cream,blue]))
 if j%2:gem(x+14,-1,z-11,5,cream)
emit('Bunting')
for i in range(4):
 box((i-1.5)*48,0,24,46,48,44,paint(wood,rand(.7,1.1)))
for i in [-1,1]:
 box(i*88,0,92,11,14,184,wood)
 beam((i*88,0,183),(i*88,-104,143),8,rim)
for i in range(13):
 x=(i-6)*16
 box(x,-32,168,16,175,6,cream if i%2 else ruby,pitch=.36)
 box(x,-111,128,16,6,22,cream if i%2 else ruby)
counter(0,-38,0,201,52)
for i in range(76):
 x,y=rand(-91,91),rand(-54,-20)
 rod(x,y,45,rand(5,15),5,choice(['eeb23a','d34429','8c9c3d','db842c']),4)
keg(118,0,0);lantern(-88,-35,56)
emit('Grocer')
# Reclaimed timbers and earthenware in the widow's room.
bed(162,635,6,'8c443c')
counter(-117,663,5,173,56);lantern(-69,674,52)
for x in [-170,-116]:flowers(x,665,52,.83)
for i in [-1,1]:box(-114+i*78,696,78,9,12,156,wood)
for z in [91,138]:
 box(-114,693,z,165,19,7,wood)
 for j in range(6):rod(-176+25*j,688,z+4,rand(12,22),10,choice([verd,rim,cream]),6)
keg(221,484,5);keg(-236,582,5,25,62)
emit('WidowKeepsakes')
# Garden masonry, niches and sash panels. Independent of the travel door.
for i in range(4):
 box(0,0,19+i*37,170,22,36,paint('b48358',rand(.8,1.1)))
for x in [-84,84]:
 box(x,0,79,17,32,164,iron);box(x,0,159,21,36,9,gold)
window(0,-15,42,32,53)
roof(0,0,151,188,76,24,blue,3)
emit('GardenWall')
# Stair edging
for side in [-1,1]:
 for i in range(4):
  y=i*100+50;h=(i+1)*50
  for j in range(2):
   xx=side*161
   box(xx,y-25+j*50,h-19+j*25,20,49,56,stone)
   box(xx,y-25+j*50,h+11+j*25,24,49,6,cream)
emit('StairCheeks')
# Rounded track margins with exposed ground between chips.
for j in range(44):
 x,y=rand(-55,55),rand(-53,53)
 box(x,y,49.25,rand(7,27),rand(6,17),.7,paint('ab6b42',rand(.72,1.12)),rand(-.2,.2))
emit('TileFringe')


# Secretary's rolltop counter. The player's approach is due south.
counter(0,0,0,163,43,39)
box(0,-15,17,152,8,33,'602c25')
for x in [-54,0,54]:
 box(x,-21,18,46,4,29,wood);border(x,-24,18,39,23,rim)
 gem(x,-26,18,8,gold)
for i in range(6):box(-46,1,43+i*2,28,20,2,cream,.02*i)
for i in [-1,1]:
 box(i*12,-2,43,23,29,2,'f4c788',i*.05)
 for j in range(5):box(i*12,-11+j*4,44.2,14,1,.3,umber)
rod(39,3,43,7,6,iron);beam((39,3,46),(47,3,68),2,cream)
lantern(66,2,43,.91)
emit('Register')
# Frame the alcoves with braced poles, ropes, saddle leather and a small skylight.
for s in [-1,1]:
 for a,b in [((s*304,548,9),(s*296,541,187)),((s*102,635,9),(s*100,635,208))]:beam(a,b,11,umber)
 for z in (28,147,157):rod(s*301,545,z,5,8,rim)
 beam((s*308,539,184),(s*94,629,210),10,wood)
 beam((s*94,629,210),(0,614,229),7,wood)
 for j in range(6):
  x=110+32*j;y=622-j*14
  face([(s*x,y,199-j*4),(s*(x+32),y-14,195-j*4),(s*(x+16),y-8,168-j*4)],ruby if j%2 else cream)
 for j in range(4):
  beam((s*(108+15*j),625-4*j,173),(s*(110+15*j),621-4*j,128+rand(-22,22)),13,paint('b38754',rand(.72,1.22)))
 lantern(s*274,508,118,.91)
emit('TentPoles')

# Broad, seamless packed earth tiles with a custom shade code in the paint alpha.
for name,c,g in [('Earth','a36848',.011),('Green','707143',.022),('Path','c59265',.033)]:
 box(0,0,48,100,100,4,c,g=g)
 emit('Tile'+name)
# Salt sandstone rim with broad stratified shelves. No collision outside the existing playable limits.
for j in range(2):
 for i in range(5):
  r=rand(56,69)
  box(rand(-5,5),rand(-6,6),-40+i*20,r*1.89,r*1.81,24,paint('904d43',rand(.72,1.21)),rand(-.09,.09))
  if i%2==0:box(0,0,-32+i*20,r*1.95,r*1.85,7,'bb7051',rand(-.05,.05))
 for i in range(12):
  x,y=rand(-43,43),rand(-41,41)
  rod(x,y,41,rand(8,20),rand(9,25),choice(['d48a58','b66a52','9e5140']),rand(8,16),0,6)
 emit('TileMesa'+str(j))
# Canvas flaps, a woven door mat, side supplies and pennants bring the street fronts down to sprite height.
for j,col in enumerate([ruby,blue,'8d713c','ca793b']):
 mat(0,-39,4,176,138,col,'fcd68e')
 for s in [-1,1]:
  beam((s*188,34,7),(s*114,35,173),10,rim)
  for t in [0,1]:beam((s*(99+t*16),6,151),(s*(159+t*21),10,17),14,cream if t else col)
  rod(s*133,18,7,169,6,wood)
  for h in [43,146,166]:rod(s*133,18,h,5,8,gold)
  lantern(s*147,8,82,1.48)
  for i in range(9):box(s*(116+14*i),18+i*6,162-rand(4,12),9,3,rand(11,31),cream)
 x=216 if j%2 else -216
 keg(x,12,4,37,73);keg(x+50,42,3,29,55)
 if j==1 or j==2:
  flowers(-x,-4,2,1.48);flowers(-x-30,42,1,1.8)
 else:
  counter(-x,21,1,114,61,49);keg(-x+34,17,53,12,28);lantern(-x-39,18,53)
  for i in range(5):box(-x-24+9*i,11,53,7,24,7,choice([rim,cream,col]))
 emit('DoorCloth'+str(j))
# A circular paddock with an opening on the south-west side.
def ringrail(w,d,gap,clr):
 for i in range(32):
  def f(j,h):return (w*sin(j*pi/16),-d*cos(j*pi/16),h)
  if min(i,32-i)<=gap:continue
  p=f(i,0);rod(*p,89,10,wood);rod(p[0],p[1],80,11,12,rim)
  if i==31-gap:continue
  for h in [24,63]:
   beam(f(i,h),f(i+1,h),12,clr,17)
  v=f(i+.5,51);box(*v,9,9,9,iron)
  mid=f(i+.5,39);dif=V(f(i+1,0))-V(p)
  hull(*mid,dif.length+2,10,85,atan2(dif.y,dif.x))
ringrail(828,569,1,'c68950');emit('Paddock')
ringrail(1060,642,1,'d39c60');emit('Parish')
# Parallel plates and hanging brass lanterns on a sawn timber portal.
for s in [-1,1]:
 for x in [s*168,s*194]:
  box(x,0,115,26,48,230,wood)
  for z in (18,48,178,220):box(x,0,z,32,56,11,iron)
  for z in (19,48,179,219):pin(x,-28,z)
 beam((s*184,0,104),(s*93,0,209),20,wood)
 lantern(s*123,-25,94,1.94)
 for i in range(5):box(s*(221+i*22),0,57,21,18,rand(94,146),paint(wood,rand(.7,1.2)))
 for z in [27,91]:box(s*269,0,z,118,30,14,umber)
 hull(s*227,0,92,130,46,199)
box(0,0,221,461,68,31,wood);box(0,-34,227,465,6,6,rim)
gem(0,-38,218,36,gold)
emit('Threshold')
# Stripe awnings on the three food and supply carts.
for j,c in enumerate([ruby,blue,'d58335']):
 for s in [-1,1]:
  for t in [-1,1]:box(s*153,t*86,101,12,12,202,wood)
  beam((s*153,-101,165),(s*153,102,220),13,rim)
  lantern(s*138,-85,103,1.19)
 for i in range(15):
  x=(i-7)*24
  box(x,0,196,24.3,255,8,c if i%2==0 else cream,pitch=.265)
  box(x,-121,144,24,6,39,c if i%2==0 else cream)
  face([(x-12,-123,127),(x+12,-123,127),(x,-123,113)],c if i%2==0 else cream)
 box(0,87,79,296,12,140,wood)
 for z in [44,101,145]:box(0,71,z,297,37,7,rim)
 for i in range(9):
  rod(-120+30*i,66,50,rand(14,33),10,choice([gold,verd,ruby]),6)
 counter(0,-83,0,281,59,43)
 for i in range(3):
  x=-90+i*90
  box(x,-84,50,80,47,11,umber)
  for t in range(24):rod(x+rand(-32,32),-85+rand(-16,16),52,rand(5,13),6,['d54322','e6b243','91a74a'][i],6)
 hull(0,-83,23,274,42,43)
 keg(204,-35,1,27,58)
 emit('Arcade'+str(j))
# Well-to-cistern conduit bends behind the outskirts.
for p,q in [((0,0,24),(0,-975,24)),((0,-975,24),(1230,-975,24)),((1230,-975,24),(1230,-2070,24))]:
 bar(p,q,19,'c35632',12)
 for i in range(0,int((V(q)-V(p)).length)+1,160):
  a=(V(q)-V(p)).normalized();v=V(p)+a*i
  bar(v-a*10,v+a*10,26,iron);bar(v-a*6,v+a*6,27,gold)
for x,y in [(0,-975),(1230,-975)]:
 rod(x,y,2,45,29,wood);rod(x,y,40,11,23,gold)
emit('Aqueduct')
# Hearth quarter and orchard.
for j in range(2):
 for i in range(5):
  r=rand(45,89)
  bar((rand(-43,43),rand(-51,51),0),(rand(-60,60),rand(-38,38),r),rand(22,41),choice(['874236','b46b4d','99614d']),6,rand(15,38))
 for t in range(9):
  x,y=rand(-100,96),rand(-88,89)
  for i in range(8):beam((x,y,1),(x+rand(-19,19),y+rand(-16,16),rand(18,36)),4,choice(['caa34a','a78d41','897342']))
 emit('Outcrop'+str(j))
# A small wind-bent olive with a silhouette of clustered three-tone leaf crowns.
for i in [-1,1]:
 beam((0,0,1),(i*26,6,131),31,'663a2d')
 beam((i*26,6,128),(i*115,0,218),19,wood)
 for j in range(8):
  t=j/7
  x=i*(t*116+rand(-18,18));y=rand(-58,58);z=264-t*68+rand(-6,28)
  for k in range(9):
   u=x+rand(-37,37);v=y+rand(-41,41);w=z+rand(-18,18)
   rod(u,v,w-32,50,rand(27,51),choice(['56552e','555331','6d7536','929347']),rand(29,49),0,7)
   rod(u,v,w+16,25,rand(28,49),choice(['9e9d51','b1a94c','c1aa58','d2ba69']),rand(14,34),0,7)
for i in [-1,1]:beam((0,0,30),(i*76,0,3),21,wood)
hull(0,0,86,51,50,165)
emit('Olive')

# A distant sunset card uses a separate shader code. It has no collision or shadow geometry.
face([(-11700,0,-1250),(11700,0,-1250),(11700,0,5550),(-11700,0,5550)],'c67452',.055)
emit('Sunset')
# Silhouettes for the irregular sandstone shelf and the edge of the mine cutting.
for t in range(3):
 for i in range(13):
  x,y=rand(-178,178),rand(-64,56)
  r=rand(41,91)
  h=rand(64,182)+y*.75
  col=choice(['83453e','984938','6d3b38','914139','7c413c'])
  bar((x,y,-16),(x+8,y,h),r,col,6,r*.64)
  bar((x+8,y,h-9),(x+8,y,h+4),r*.65,paint(col,1.28),6,r*.6)
  for k in range(4):
   z=rand(.10,.91)*h
   bar((x+z/h*8,y,z-3),(x+z/h*8,y,z+4),r*(1.07-z/h*.36),paint(col,rand(.72,1.16)),6)
 emit('Shelf'+str(t))
# Trail of small path stones, worn down and embedded in the sand.
for i in range(78):
 x=rand(-243,243);y=rand(-75,75)
 r=rand(2.5,11)
 rod(x,y,-5,rand(6,10),r,choice(['743f34','cf9065','d5a171','9f6344','aa603f']),r*.69,0,6)
emit('Gravel')

# Spread out the kit for inspection only after exporting local-space FBXs.
(out/'Geometry.json').write_text(json.dumps(meta,indent=2))
mat_preview=bpy.data.materials.new('Swatches')
mat_preview.use_nodes=True
nodes=mat_preview.node_tree.nodes
col=nodes.new('ShaderNodeVertexColor')
col.layer_name='Preview'
mat_preview.node_tree.links.new(col.outputs['Color'],nodes.get('Principled BSDF').inputs['Base Color'])
for index,k in enumerate(meta):
 n='SM_RB_'+k;obj=bpy.data.objects[n]
 obj.data.materials.append(mat_preview)
 delta=V(((index%9)*16,(index//9)*26,0))
 obj.location+=delta
 for child in [o for o in scene.objects if o.name.startswith('UCX_'+n+'_')]:
  child.location+=delta
for space in (a.spaces.active for a in bpy.context.screen.areas if a.type=='VIEW_3D'):
 space.shading.color_type='VERTEX'
 space.region_3d.view_location=(62,84,1)
 space.region_3d.view_distance=180
 space.overlay.show_floor=False
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Camp.blend'))

