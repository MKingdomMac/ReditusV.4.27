"""Blender 4.5 prop functions used by Overlook.py."""
from pathlib import Path
exec((Path(__file__).parent/'Model.py').read_text(encoding='utf-8-sig'))
# The door sill is at local Y = 0.
start()
cream='ffdda1';rust='a44d2a';night='29202c';ruby='9b2632';blue='365670';stone='ac8062'
def rod(x,y,z,h,r,c,r2=None,g=0,n=10):bar((x,y,z),(x,y,z+h),r,c,n,r2,g)
def band(x,y,z,r,c,w=3,n=14):arc(x,y,z,r,c,w,0,pi*2,n,False)
def pin(x,y,z,c=gold):bar((x,y,z),(x,y-2,z),2,c)
def lantern(x,y,z,s=1):
 # One masked, two-sided sprite. All detail, including the bail, is painted.
 # Its transparent margins keep the texels square on a vertical plane.
 w=43*s
 l=x-w*.5
 y-=7*s
 lantern_faces.add(len(faces))
 face([(l,y,z),(l+w,y,z),(l+w,y,z+w),(l,y,z+w)],'ffb246')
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
