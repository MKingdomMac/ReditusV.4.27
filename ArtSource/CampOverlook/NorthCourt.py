"""Original architecture for the north end of the camp. Blender 4.5, +Y points away from camera."""
from pathlib import Path
exec((Path(__file__).parent/'Craft.py').read_text(encoding='utf-8-sig'))
rng.seed(421)
ink='291c20'; dark='472622'; beamwood='61342a'; terra='99492f'; oak='a15c3d'; brick='ac6a49'; ivory='ffdda4'; sand='da9a62'
stone='b77351'; ochre='d19450'; brass='e1a64b'; teal='275457'; petrol='183344'; rose='951d33'; amber='ffb54e'
def circle(x,y,z,r,c,n=24,g=0):
 bar((x,y+1,z),(x,y-1,z),r,c,n,g=g)
def borderbox(x,y,z,w,h,sw,c):
 for side in (-1,1):
  box(x+w*.5*side,y,z,sw,sw,h+sw,c)
  box(x,y,z+h*.5*side,w,sw,sw,c)
def rosace(x,y,z,r):
 for k,(q,c) in enumerate([(1.14,ink),(1.06,brass),(.96,beamwood),(.86,petrol)]):circle(x,y-k*1.6,z,r*q,c,32)
 for j in range(8):
  a=j*pi/4
  p=lambda b,d:(x+cos(b)*d*r,y-7,z+sin(b)*d*r)
  face([p(a,.17),p(a-.31,.47),p(a,.80),p(a+.31,.47)],rose if j%2 else amber,.19)
  circle(*p(a+.39,.91),r*.041,ivory,6)
 circle(x,y-9,z,r*.34,ink)
 circle(x,y-11,z,r*.26,'ffbf55',12,.46)
def banner(x,y,z,w,h):
 beam((x-w*.72,y,z+3),(x+w*.72,y,z+3),5,brass)
 for i in range(13):
  a=x-w/2+w*i/13
  bottom=z-h+abs(i-6)*w*.049
  box(a,y+1.8*cos(i),.5*(z+bottom),w/13+.4,2,z-bottom,paint(rose,.76+.25*cos(i*.93)))
 for s in (-1,1):
  box(x+s*w*.44,y-3,z-h*.44,2.1,2,h*.86,brass)
  beam((x+s*w*.44,y-4,z-h+w*.26+5),(x,y-4,z-h+6),3,ochre)
 circle(x,y-5,z-h*.41,w*.26,ink)
 circle(x,y-7,z-h*.41,w*.215,brass)
 gem(x,y-10,z-h*.41,w*.157,rose)
def arch(x,y,z,w,h,glass=True):
 r=w*.5; mid=z+h-r
 for dep,thick,c in [(0,10,ink),(-2,6,stone),(-4,3,brass),(-6,0,dark)]:
  q=r+thick;box(x,y+dep,(mid+z)*.5,2*q,3,mid-z,c)
  face([(x+q*cos(i*pi/14),y+dep-1.4,mid+q*sin(i*pi/14)) for i in range(15)],c)
 if glass:
  for j in range(4):
   for k in range(3):
    box(x+(.5-j/3)*w*.66,y-10,z+5+(k+.5)*(mid-z-8)/3,w*.283,2,(mid-z-13)/3-1,choice(['ffb243','ffcf6c','f39130']),g=rand(.12,.35)) if j<3 else None
  for i in range(6):
   a=i*pi/6
   face([(x,y-10,mid),(x+cos(a+.055)*(r-3),y-10,mid+sin(a+.055)*(r-3)),(x+cos(a+.466)*(r-3),y-10,mid+sin(a+.466)*(r-3))],amber,.36)
  for s in (-1,1):
   u=x+s*(r+18)
   box(u,y-3,mid*.5+z*.5,18,6,mid-z+6,teal)
   for j in range(10):box(u,y-7,z+(j+.5)*(mid-z)/10,15,3,(mid-z)/13,paint('53918a',rand(.65,1.12)))
  box(x,y-6,z,w+62,20,8,ink)
  box(x,y-9,z+3,w+67,24,5,sand)
 else:
  for i in range(10):
   u=(i-4.5)*w*.096
   t=(mid-z)+(r*r-u*u)**.5-4
   box(x+u,y-10,z+t*.5,w*.09,5,t,paint('844326',rand(.68,1.26)))
  for s in (-1,1):
   for h2 in [14,70,95]:
    box(x+s*r*.60,y-15,z+h2,r*.82,4,5,ink)
    for u in [.35,.8]:circle(x+s*r*u,y-19,z+h2,1.9,brass,7)
   circle(x+10*s,y-18,z+50,6,ink)
   circle(x+10*s,y-20,z+50,3.4,brass)
  box(x,y-14,z+h/2,3,3,h,dark)
  arc(x,y-14,mid,r+7,sand,7,0,pi,14)
  box(x,y-16,z+h+6,17,9,19,ivory)
def ridgeRoof(x,y,z,w,d,h,tint):
 # Broken courses of glazed clay roof tiles.
 box(x,y,z-6,w+8,d+6,16,dark)
 for s in (-1,1):
  yy=y+s*d/2
  beam((x-w/2,yy,z),(x+w/2,yy,z),10,brass)
  for row in range(10):
   def pt(u,v,off=0):return (x+w*u,y+s*d*.5*(1-v),z+h*v**1.16+off)
   count=max(8,int(w/29))
   for i in range(count+1):
    lo=max(-.5,(i-.5*(row%2))/count-.5);hi=min(.5,(i+1-.5*(row%2))/count-.5)
    if hi-lo<.001:continue
    a=row/10;b=(row+1)/10
    shade=paint(tint,rand(.62,1.22))
    face([pt(lo,a,4),pt(hi,a,4),pt(hi,b),pt(lo,b)],shade)
    face([pt(lo,a,4),pt(hi,a,4),pt(hi,a),pt(lo,a)],paint(shade,.59))
    if i%3==0:beam(pt(lo,a,3),pt(lo,b,3),2,paint(tint,1.12))
  for sign in [-1,1]:
   beam((x+sign*w/2,yy,z+4),(x+sign*w/2,y,z+h+5),9,beamwood)
   face([(x+sign*(w/2-7),yy,z),(x+sign*(w/2-7),y,z+h),(x+sign*(w/2-7),y,z)],beamwood)
 bar((x-w/2-4,y,z+h),(x+w/2+4,y,z+h),9,teal)
def cornice(x,y,z,w,d):
 for j,(h,v,c) in enumerate([(-5,0,beamwood),(3,9,oak),(9,15,ink),(14,19,ochre)]):
  box(x,y,z+h,w+v,d+v,6,c)
def column(x,y,z,h):
 box(x,y,z+h/2,16,15,h,beamwood)
 box(x+4,y-8,z+h/2,4,3,h,oak)
 for i,c in [(3,ink),(10,ochre),(h-18,oak),(h-8,brass)]:box(x,y,z+i,22,22,6,c)
def foundation(x,y,w,d):
 box(x,y,22,w+9,d+12,45,beamwood)
 for i in range(int(w/39)):
  box(x-w/2+(i+.5)*39,y-d/2-6,22,37,9,38,paint(stone,rand(.69,1.22)))
 box(x,y,46,w+14,d+16,7,sand)
# High Priest's home. Set-back side bays, second floor, central rose and a private balcony.
for s in (-1,1):
 x=267*s
 box(x,272,169,315,394,281,'d29a65')
 foundation(x,272,315,394)
 hull(x,272,152,313,394,320)
 for j in range(48):
  px=rand(-143,143)
  box(x+px,74.5,rand(57,290),rand(5,29),1.6,rand(3,12),paint('d39c63',rand(.79,1.09)))
 for zz in [162,302]:cornice(x,272,zz,319,404)
 for u in [-145,0,145]:column(x+u,64,44,263)
 for v in [-72,72]:
  arch(x+v,58,66,54,79)
  arch(x+v,57,195,58,89)
 for z in (148,288):
  for j in range(9):box(x+(j-4)*35,56,z+2,10,28,14,beamwood)
 for j in range(5):column(423*s,95+j*87,45,262)
 ridgeRoof(x,271,314,353,465,92,'39636a')
 for j in range(2):box(x+s*120,416,407+j*36,45,48,42,'935839')
 box(x+s*120,416,467,57,60,13,stone)
 box(x+s*120,416,475,51,53,8,ink)
box(0,245,172,250,490,332,'e8b679')
hull(0,245,165,248,490,336)
foundation(0,245,250,490)
cornice(0,245,172,260,500)
for u in [-113,113]:column(u,-4,29,307)
arch(0,-10,33,101,128,False)
for u in [-83,83]:
 lantern(u,-31,99,1.13)
 beam((u,-7,148),(u,-36,148),4,iron)
 banner(u,-18,318,37,106)
for i in range(4):
 box(0,-23-i*24,16.5-4*i,221+13*i,26,33-i*8,paint('b98460',1-i*.061))
 box(0,-36-i*24,33-8*i,226+i*13,5,3,ivory)
 hull(0,-23-i*24,16-4*i,221+13*i,24,32-8*i)
box(0,237,334,282,527,19,beamwood)
ridgeRoof(0,243,342,294,534,113,'31535c')
face([(-138,-27,339),(138,-27,339),(0,-27,465)],'b17a4a')
for s in (-1,1):
 beam((151*s,-30,333),(0,-30,470),16,ink)
 beam((153*s,-37,340),(0,-37,477),6,brass)
 beam((130*s,-30,346),(0,-30,453),6,rim)
 beam((109*s,-38,349),(32*s,-38,350),7,wood)
rosace(0,-41,394,42)
rod(0,-30,463,57,4,brass,2)
gem(0,-31,505,14,brass)
arch(0,-9,194,87,117)
box(0,-36,187,248,87,12,beamwood)
box(0,-83,190,251,8,7,brass)
for j in range(-9,10):rod(j*13,-76,190,47,2.7,wood)
box(0,-76,237,248,9,9,oak)
for s in (-1,1):
 for h in [191,237]:box(s*119,-38,h,8,75,9,oak)
 for j in range(4):rod(s*119,-j*17,191,47,3,beamwood)
 rod(s*119,-76,186,60,6,brass)
 beam((s*104,-6,136),(s*104,-73,186),11,dark)
banner(0,-86,236,64,68)
emit('PriestHouse')
# Octagonal timber lookout, salvaged masonry courses, a brass warning bell and a small cap.
def tiles(x,y,z,r,h,n=8,tint='345860',top=12):
 def v(a,t,up=0):
  radius=r*(1-t)+top*t
  return V((x+radius*sin(a),y-radius*cos(a),z+t*h+up))
 for i in range(n):
  a=(i-.5)*2*pi/n;b=a+2*pi/n
  def q(t,u,k):return v(a,t,k).lerp(v(b,t,k),u)
  for row in range(8):
   t=row/8;f=(row+1)/8
   s=max(2,int((1-t)*r*(b-a)/19))
   for j in range(s):
    p=j/s;l=(j+1)/s
    face([q(t,p,4),q(t,l,4),q(f,l,0),q(f,p,0)],paint(tint,rand(.76,1.19)))
    face([q(t,p,4),q(t,l,4),q(t,l,0),q(t,p,0)],dark)
  beam(v(a,0,5),v(a,1,3),5,brass)
  beam(v(a,0,1),v(b,0,1),10,dark)
  beam(v(a,0,-3),v(b,0,-3),4,ochre)
def octagon(r,z,a):return V((sin(a)*r,-cos(a)*r,z))
def disk(r,z,h,c):rod(0,0,z,h,r,c,n=16)
disk(175,0,22,beamwood);disk(164,18,183,'ad6a46')
for j in range(7):
 for i in range(20):
  a=(i+.5*(j%2))*pi/10
  p=octagon(163,15+j*26,a);q=octagon(163,15+j*26,a+.298)
  beam(p,q,6,paint('b87853',rand(.75,1.1)),24)
for z,c,r in [(0,ink,181),(12,stone,183),(25,sand,176),(172,beamwood,173),(189,stone,179),(202,brass,189),(215,ink,203),(223,oak,200)]:disk(r,z,11,c)
for i in range(8):
 a=(i-.5)*pi/4;b=(i+.5)*pi/4
 p=octagon(155,220,a);q=octagon(155,220,b)
 col=octagon(156,8,a)
 rod(*col,349,11,beamwood,8)
 for z in (45,161,230,339):
  rod(*octagon(156,z,a),11,13,brass if z==339 else oak)
 beam(octagon(150,136,a),octagon(208,213,a),13,ink)
 beam(octagon(184,262,a),octagon(184,262,b),7,wood)
 for j in range(6):bar(octagon(184,227,a).lerp(octagon(184,227,b),j/6),octagon(184,262,a).lerp(octagon(184,262,b),j/6),2.8,beamwood)
 beam(p+Z*92,p+Z*135+(q-p)*.4,9,rim)
 beam(q+Z*92,q+Z*135+(p-q)*.4,9,rim)
 beam(p+Z*135,q+Z*135,17,beamwood)
 if i in (1,7,3,5):
  beam(p+Z*15,q+Z*123,8,oak)
  beam(p+Z*123,q+Z*15,8,oak)
 if i!=0:beam(octagon(143,84,a+.38),octagon(143,136,a+.38),16,ink,14)
arch(0,-166,12,78,128,False)
for s in (-1,1):
 banner(100*s,-154,196,49,118)
 lantern(s*67,-166,95,1.09)
disk(181,354,12,ink)
rod(0,0,274,53,41,ochre,23,n=16)
disk(47,272,10,brass);disk(41,268,6,dark);disk(10,257,12,brass);disk(8,324,37,dark)
tiles(0,0,367,218,101,8,'334e5a',45)
disk(43,468,12,brass);disk(30,478,23,ink)
rod(0,0,500,24,43,'3a6363',6,n=8)
rod(0,0,522,101,4,brass,1.5)
for i in range(14):
 x=i*9
 mid=578+8*sin(i*.6)-i
 box(x,2*cos(i),mid,9.4,3,54-abs(6-i)*2,paint(rose,1-.24*sin(i*.75)))
 box(x,2*cos(i),mid+25-abs(6-i),9.4,4,3,brass)
gem(40,-6,577,13,brass)
for i in range(4):hull(0,0,114,306,135,235,i*pi/4)
# The carved door and its hardware extend past the octagonal stone footing.
hull(0,-167,74,155,48,151)
emit('BellWatch')
# Coping on the two stair runs.
for sign in [-1,1]:
 x=sign*148
 for y,z in [(18,0),(183,100),(316,100),(478,200)]:
  box(x,y,z+28,26,25,62,stone)
  box(x,y,z+58,31,31,9,sand)
  box(x,y,z+68,19,19,11,beamwood)
  rod(x,y,z+73,12,9,brass,1)
 for y,z,Y2,Z2 in [(18,0,183,100),(183,100,316,100),(316,100,478,200)]:
  for h,c,w in [(20,wood,8),(49,beamwood,10),(55,ochre,3)]:
   beam((x,y,z+h),(x,Y2,Z2+h),w,c)
  for i in range(1,5):
   t=i/5;rod(x,y+(Y2-y)*t,z+(Z2-z)*t+19,34,3,wood)
emit('StepRail')
# Enclosed stone well on a ring of older paving. Narrow wooden windlass and brass bucket.
for k in range(14):
 for j in range(4):
  t=(k+.5*(j%2))*pi/7
  a=octagon(64,j*12+7,t)
  b=octagon(64,j*12+7,t+.425)
  beam(a,b,15,paint(stone,rand(.84,1.22)),11)
 a=octagon(68,51,k*pi/7);b=octagon(68,51,k*pi/7+.44)
 beam(a,b,22,paint('e4bf87',rand(.8,1.1)),9)
disk(59,8,30,ink);disk(55,39,1,'215660')
for s in (-1,1):
 column(s*66,0,33,128)
 beam((s*66,0,112),(s*19,0,161),7,beamwood)
bar((-96,0,107),(83,0,107),5,iron)
bar((-13,0,107),(12,0,107),10,sand)
for x in range(-12,14,5):bar((x,0,107),(x+2,0,107),11,wood)
rod(0,0,36,70,1.8,sand)
beam((-93,0,106),(-93,0,81),6,wood)
box(-101,0,81,18,5,6,ink)
ridgeRoof(0,0,162,208,135,44,'397578')
for s in [-1,1]:beam((0,-72,207),(s*100,-72,162),7,brass)
gem(0,-73,177,13,brass)
rod(43,-58,53,22,10,oak,14)
for z in [58,73]:band(43,-58,z,13,iron,3)
arc(43,-58,76,13,ink,1.6)
hull(0,0,44,119,118,90)
emit('CourtWell')
# Rose bushes in small banks of earth irrigated by the well.
def spray(x,y,z,size,a,flower):
 # Crossed stepped, pixel-edged sprays. Each leaf catches light on its upper edge.
 u=V((cos(a),sin(a),0));v=V((-sin(a),cos(a),0));p=V((x,y,z))
 for k,w in enumerate((1,2,3,3,2,1)):
  t=k/6
  pos=p+u*t*size+Z*(size*(t-.55*t*t))
  c=choice(['374226','507438','677439','486233','788136']) if k<4 else choice(['869446','99a755','698443'])
  face([pos-v*size*.06*w,pos+v*size*.06*w,pos+v*size*.06*w+u*size*.18+Z*size*.1,pos-v*size*.06*w+u*size*.18+Z*size*.1],c)
 if flower:
  pos=p+u*size*.4+Z*size*.84
  bar(p,pos,1.1,'617135',4)
  hue=choice(['dc3849','b41539','f39647','e92e45','fff3ad'])
  for i in range(4):
   k=pos+V((cos(i*1.57)*4,sin(i*1.57)*3,3*(i%2)))
   box(*k,6,6,7,paint(hue,.72+.22*(i%3)),i*1.57)
  box(*(pos+Z*6),5,5,4,'ffcf74',g=.08)
for n in range(2):
 w=254;d=115
 box(0,0,5,w,d,12,'4b3023')
 for s in (-1,1):
  for j in range(8):
   box((j-3.5)*32,s*58,10,30,12,21,paint('bf8962',rand(.71,1.23)))
  for j in range(4):box(s*127,(j-1.5)*28,10,13,27,20,paint(stone,rand(.72,1.13)))
 for j in range(46):
  x=rand(-112,112);y=rand(-43,43)
  for k in range(5):
   spray(x,y,10,rand(21,53),k*1.26+j,(k==0 or k==2) if n==0 else k==0)
 hull(0,0,17,w-10,d-10,30)
 emit('Roses'+str(n))
# A low repaired courtyard wall, partially rebuilt with iron railings.
for width,key in [(185,'ShortWall'),(246,'CourtWall')]:
 box(0,0,18,width,21,36,dark)
 for j in range(2):
  for i in range(7):
   box(width*((i+.5)/7-.5),0,9+j*18,width/7-1,26,17,paint(stone,rand(.71,1.2)))
 box(0,0,37,width,29,6,sand)
 for z in [44,73]:box(0,0,z,width,5,5,iron)
 for i in range(int(width/14)):
  u=width*((i+.5)/int(width/14)-.5)
  rod(u,0,41,37,1.7,ink,n=5)
  rod(u,0,78,9,3,brass,0.2,0,5)
 for s in [-1,1]:
  x=width*.5*s
  box(x,0,41,20,25,83,'bd8052')
  box(x,0,81,26,31,9,stone)
  box(x,0,88,24,27,6,sand)
 hull(0,0,41,width,22,82)
 emit(key)
# Windblown fig trees, angular foliage and split branches.
for i in [-1,1]:
 c='71392b'
 rod(0,0,0,100,17,c,11)
 for t in range(7):
  a=t*2*pi/7
  bar((0,0,34),(cos(a)*36,sin(a)*36,1),10,c,6,3)
 for t,(x,y,z) in enumerate([(-82,0,132),(75,7,144),(8,52,179),(-21,-22,194),(23,6,223),(-48,66,128)]):
  x*=i
  elbow=(x*.47,y*.66,z-35)
  bar((0,0,63),elbow,10,c,6,6)
  bar(elbow,(x,y,z),6,beamwood,6,2)
  for j in range(26):
   a=rand(0,2*pi);r=rand(0,58)
   h=rand(-14,26)-r*.33
   col=paint(choice(['536735','67833e','3a5a31','8b9947','54622c']),1.1+h*.013)
   pos=(int((x+cos(a)*r)/5)*5,int((y+sin(a)*r)/5)*5,int((z+h)/5)*5)
   box(*pos,rand(31,55),rand(27,47),rand(22,34),col,rand(-.28,.28))
   for j2 in range(5):
    px,py,pz=pos
    box(px+rand(-24,24),py+rand(-21,21),pz+rand(6,22),12,11,8,paint(col,rand(1.1,1.5)))
   if j%5==0:box(pos[0],pos[1]-21,pos[2]-7,7,7,8,choice(['d95024','e88127']))
 hull(0,0,42,40,40,89)
 emit('Fig'+str((i+1)//2))
for i in [-1,1]:
 box(i*56,0,21,13,36,42,stone)
 column(i*56,21,39,50)
for k in range(4):box(0,-17+k*11,43,143,10,5,paint(wood,.83+.08*k))
for z in (62,75):box(0,23,z,143,5,9,rim)
hull(0,0,24,130,40,48)
emit('CourtBench')
# Rendered fire and smoke are separate UE4 particle emitters, independently editable.
for i in range(15):
 a=i*2*pi/15
 box(47*cos(a),47*sin(a),6,16,19,13,choice(['ad7d5e','c39c73','754834','e3bc90']),a)
rod(0,0,1,4,40,'463232')
for a in (.4,1.3,2.6):box(0,0,7,64,13,8,iron,a)
for i in range(38):
 box(rand(-22,22),rand(-21,21),10,rand(3,9),6,4,choice(['f85524','f29731','933320']),g=.18)
for s in (-1,1):beam((54*s,0,0),(35*s,0,90),5,ink)
beam((-46,0,82),(46,0,82),5,iron)
rod(0,0,43,18,18,coal,22)
band(0,0,61,22,rim,2.7)
rod(0,0,62,1,19,'c65522',g=.18)
arc(0,0,61,20,iron,2)
hull(0,0,24,82,82,56)
emit('Cookfire')
(out/'NorthGeometry.json').write_text(json.dumps(meta))
# Keep each building and prop independently editable in the source scene.
for part,x,y in [('PriestHouse',0,1660),('BellWatch',1650,1660),('CourtWell',0,1025),('StepRail',1650,600),
 ('Roses0',-409,1240),('Roses1',409,1240),('CourtBench',400,1080),('Fig0',-510,1000),('Fig1',503,975),
 ('CourtWall',405,624),('ShortWall',-440,624),('Cookfire',-74,110)]:
 obj=bpy.data.objects['SM_RC2_'+part]
 obj.location=(x*.01,y*.01,2 if part=='BellWatch' else 0)
 for m in [b for b in bpy.data.objects if b.name.startswith('UCX_'+obj.name+'_')]:
  m.location+=obj.location
for area in bpy.context.screen.areas:
 if area.type=='VIEW_3D':
  area.spaces.active.shading.color_type='VERTEX'
  area.spaces.active.region_3d.view_distance=35
  area.spaces.active.region_3d.view_location=(6,12,1)
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'NorthCourt.blend'))

