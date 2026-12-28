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
(out/'Vista.json').write_text(json.dumps(meta,indent=2))
