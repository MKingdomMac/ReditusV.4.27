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
(out/'NewParts.json').write_text(json.dumps(meta,indent=2))
