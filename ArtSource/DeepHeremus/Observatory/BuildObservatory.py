"""Blender 4.5 background build. Centimetres, +Y north in Blender, -Y in Unreal.
UV0 is a planar projection for tangents. UV1 and UV2 hold paint and emission.
"""
import bpy,math,random,json
from math import pi,sin,cos,radians,atan2
from mathutils import Vector as V,Matrix
from pathlib import Path
out=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
rng=random.Random(410)
rand,choice=rng.uniform,rng.choice
X,Y,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
meta={}
def start():
 global pts,faces,paints,hulls
 pts=[];faces=[];paints=[];hulls=[]
def paint(c,f=1):
 if type(c)==str:c=tuple(bytes.fromhex(c))
 return tuple(min(255,max(0,int(q*f))) for q in c)
def face(p,c,g=0):
 j=len(pts);pts.extend(tuple(v*.01 for v in q) for q in p)
 faces.append(tuple(range(j,j+len(p))));paints.append((*paint(c),g))
def box(x,y,z,w,d,h,c,a=0,g=0,tilt=0,pitch=0):
 m=Matrix.Rotation(a,3,'Z')@Matrix.Rotation(tilt,3,'Y')@Matrix.Rotation(pitch,3,'X')
 v=[V((x,y,z))+m@V((i*w*.5,j*d*.5,k*h*.5)) for k in (-1,1) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
 for ids,f in [((0,3,2,1),.62),((0,1,5,4),.96),((1,2,6,5),.8),((2,3,7,6),.85),((3,0,4,7),.9),((4,5,6,7),1.1)]:
  face([v[i] for i in ids],paint(c,f),g)
def beam(p,q,w,c,d=None,g=0):
 v=V(q)-V(p);m=(V(q)+V(p))*.5
 box(*m,v.length,w,d or w,c,atan2(v.y,v.x),g,-atan2(v.z,math.hypot(v.x,v.y)))
def bar(p,q,r,c,n=8,r2=None,g=0):
 a,b=V(p),V(q);u=(b-a).normalized();t=u.orthogonal().normalized();s=u.cross(t)
 ring=lambda P,R:[P+R*(t*cos(i*2*pi/n)+s*sin(i*2*pi/n)) for i in range(n)]
 v=ring(a,r);e=ring(b,r if r2 is None else r2)
 face(v[::-1],paint(c,.7),g);face(e,paint(c,1.1),g)
 for i in range(n):face([v[i-1],v[i],e[i],e[i-1]],paint(c,.95+.13*sin((i+.6)*2*pi/n)),g)
def plate(poly,z,h,c,g=0):
 p=[V((x,y,z)) for x,y in poly];q=[x+Z*h for x in p]
 face(p[::-1],paint(c,.7),g);face(q,c,g)
 for i in range(len(p)):face([p[i-1],p[i],q[i],q[i-1]],paint(c,.71),g)
def hull(x,y,z,w,d,h,a=0,pitch=0):hulls.append(((x,y,z),(w,d,h),a,pitch))
def arc(x,y,z,r,c,w,lo=0,hi=pi,n=18,wall=True,g=0):
 def q(t):return (x+r*cos(t),y,z+r*sin(t)) if wall else (x+r*cos(t),y+r*sin(t),z)
 for i in range(n):beam(q(lo+i*(hi-lo)/n),q(lo+(i+1)*(hi-lo)/n),w,c,g=g)
def emit(name):
 n='SM_DH_Observatory_'+name
 m=bpy.data.meshes.new(n);m.from_pydata(pts,[],faces);m.update()
 assert not m.validate(),n
 m.uv_layers.new(name='Surface');m.uv_layers.new(name='PaintRG');m.uv_layers.new(name='PaintB_Light')
 m.color_attributes.new(name='Preview',type='BYTE_COLOR',domain='CORNER')
 surf,uv,blue=m.uv_layers
 preview=m.color_attributes['Preview']
 for f,(r,gr,b,g) in zip(m.polygons,paints):
  axis=max(range(3),key=lambda j:abs(f.normal[j]))
  for j in f.loop_indices:
   pos=m.vertices[m.loops[j].vertex_index].co
   surf.data[j].uv=(pos[(axis+1)%3],pos[(axis+2)%3])
   uv.data[j].uv=(r/255,1-gr/255);blue.data[j].uv=(b/255,1-g)
   preview.data[j].color_srgb=(r/255,gr/255,b/255,1)
 obj=bpy.data.objects.new(n,m);scene.collection.objects.link(obj)
 group=[obj]
 for i,(p,d,a,t) in enumerate(hulls):
  bpy.ops.mesh.primitive_cube_add(size=1,location=tuple(k*.01 for k in p))
  b=bpy.context.object;b.name='UCX_'+n+'_%02d'%i;b.dimensions=tuple(k*.01 for k in d)
  bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
  b.rotation_euler=(t,0,a);b.hide_render=True;group.append(b)
 bpy.ops.object.select_all(action='DESELECT')
 for ob in group:ob.select_set(True)
 bpy.context.view_layer.objects.active=obj
 bpy.ops.export_scene.fbx(filepath=str(out/(n+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False,colors_type='NONE')
 for ob in group[1:]: ob.hide_set(True)
 meta[name]=[len(faces),len(hulls)]
 print('Built',n,meta[name])
 start()
coal='241b21';iron='4b3731';umber='653621';wood='884628';rim='b96d39';gold='dd9742';shine='ffe59c';verd='42837c'
# Apron and landing. A continuous sloping collision surface keeps the pawn at a stable height on the steps.
start()
box(0,0,-46,600,320,86,'463235')
hull(0,0,-10,598,318,20)
for s in [-1,1]:
 x,w=(-206,188) if s<0 else (166,268)
 box(x,-156,-10,w,13,22,iron);box(x,-158,1,w,12,3,'af7a49')
 for i in range(9):
  xx=x+w*(i-4)/9
  box(xx,-163.3,-9,2,2,3,gold)
  box(xx,-154,-40,w/9-1,14,rand(29,50),choice(['573e32','694330','503831']))
for i in range(8):
 y=-161-i*13.6;z=-i*8.55
 box(-39,y,z-8,140,14,15,'76533f')
 box(-39,y-3,z-1,143,12,2,choice(['ad8c6e','bb9065','aa7950']))
 box(-39,y-8,z-2,143,2,2,'dcb47c')
 for s in [-1,1]:box(-39+s*70,y,z-9,8,14,33,iron)
for x in [-110,32]:
 beam((x,-152,10),(x,-267,-60),9,'af784b')
 box(x,-158,10,11,12,24,'a37850');box(x,-158,23,13,14,3,gold)
 hull(x,-206,-12,9,119,75)
hull(-39,-212,-40,135,143,14,0,radians(31.6))
# Front wall is split at the doorway. The original building has a solid collision shell.
hull(-204,-151,66,191,14,154);hull(165,-151,66,268,14,154)
hull(0,150,70,599,16,165)
for x in [-292,292]:hull(x,0,70,16,302,165)
emit('Foundation')
# Octagonal tiles. Hand-place dark square inlays at the four cut corners.
box(0,0,-2.6,584,310,4,'553b30')
for i in range(-8,8):
 for j in range(-4,4):
  x,y=(i+.5)*36,(j+.5)*38
  p=[(x+a,y+b) for a,b in [(-12,-18.7),(12,-18.7),(17.65,-13),(17.65,13),(12,18.7),(-12,18.7),(-17.65,13),(-17.65,-13)]]
  plate(p,-.65,.74,paint(choice(['b18b6a','ae8062','b89372','a87e5d','b38869']),rand(.91,1.05)))
  box(x+18,y+19,-.24,7.65,7.65,.73,choice(['594138','604735','443339']),pi/4)
  if rng.random()<.22:
   u=x+rand(-12,4);v=y+rand(-13,4)
   for _ in range(3):
    b=(u+rand(-3,7),v+rand(1,6),.24)
    beam((u,v,.24),b,.57,'6a4735');u,v=b[:2]

# Broken ochre plaster, skirting, arches and boards. Side walls fall away toward the viewer.
box(0,151,93,596,16,186,'bb8451')
for z,h,c in [(10,20,umber),(22,4,rim),(28,6,iron),(163,5,wood),(181,9,iron),(187,4,'e2a160')]:
 box(0,141,z,598,13,h,c)
for i in range(20):
 x=-285+i*30
 box(x,142,103,29,2,137,paint('b9804e',rand(.9,1.1)))
 for z in [37,151,171]:bar((x,140,z),(x,138,z),1.5,'543c2c')
 if i%4==0:box(x,139,96,3,3,134,'704435')
for i in range(140):
 x=rand(-285,285); z=choice([rand(28,48),rand(146,180),rand(40,170)])
 box(x,140,z,choice([2,4,6,11,15]),1,rand(1,6),choice(['d69959','8d5434','9d693e','d29a63']))
for s in [-1,1]:
 for i in range(10):
  y=133-i*30;h=min(183,30+(9-i)*26)
  box(s*291,y,h*.5,15,30,h,paint('a66943',rand(.86,1.09)))
  box(s*291,y,h+2,20,31,6,'784127')
  box(s*291,y,h+6,19,31,2,'de9958')
  if i%3==0:box(s*282,y,h*.5,7,7,h,iron)
 for z in [7,17,27]:box(s*282,0,z,6,296,6,iron)
 for y in [-143,139]:
  h=44 if y<0 else 193
  box(s*287,y,h*.5,21,18,h,iron)
  box(s*287,y,h,26,23,7,gold)
  box(s*284,y,h*.5,4,23,h,rim)
 for j in range(7):box(s*288,-150,5+4*j,19,7,2,wood)
for x in [-277,-186,-83,45,176,273]:
 box(x,136,94,10,13,183,'583223');box(x-3,128,94,3,3,181,rim)
 for z in [14,42,117,166,179]:
  box(x,135,z,13,16,7,iron);bar((x,127,z),(x,125,z),1.8,gold)
 for s in [1,-1]:
  if abs(x+s*35)<290:beam((x,131,137),(x+s*34,131,175),6,wood)
def window(x,boarded=False):
 y=131;z=115
 box(x,y,82,64,6,73,coal)
 for i in range(12):
  a,b=pi*i/12,pi*(i+1)/12
  face([(x,y-3,z),(x+32*cos(a),y-3,z+32*sin(a)),(x+32*cos(b),y-3,z+32*sin(b))],coal)
  beam((x+34*cos(a),y-3,z+34*sin(a)),(x+34*cos(b),y-3,z+34*sin(b)),8,choice(['d9975a','dda263','aa673c']))
 for i in [-1,0,1]:
  for k in range(4):
   zz=56+k*19
   box(x+i*18,y-4,zz,16,1,16,choice(['455970','233850','496678','32475c']),g=.03)
   if rng.random()<.75:
    xx=x+18*i; face([(xx-8,y-5,zz+7),(xx+7,y-5,zz+8),(xx-6,y-5,zz-rand(0,8))],choice(['89b6c5','afdddc','6a8992']),.16)
 for i in [-1,1]:
  box(x+i*34,y-3,80,8,12,77,'bc7743');box(x+i*28,y-5,80,4,7,76,'734323')
  box(x+i*9,y-7,81,2.7,4,69,wood)
 for zz in [47,65,84,103,116]:box(x,y-6,zz,58,6,3,'55352a')
 for k in range(6):
  a=k*pi/6;b=a+pi/6
  face([(x,y-5,z+2),(x+25*cos(a),y-5,z+2+24*sin(a)),(x+25*cos(b),y-5,z+2+24*sin(b))],choice(['496b78','436176','24324a']))
  beam((x,y-7,z+2),(x+26*cos(a),y-7,z+2+25*sin(a)),2.4,wood)
 arc(x,124,z,28,iron,4)
 box(x,y-3,43,85,20,6,'dfaa69');box(x,y-5,38,73,15,5,umber)
 if boarded:
  for i,rot in enumerate([.15,-.18,-.24]):
   box(x,116-i*3,65+i*23,83,4,11,choice(['78482c','a6693e','87482d']),tilt=rot)
   for s in (-1,1): bar((x+31*s,112-i*3,65+i*23-31*s*sin(rot)),(x+31*s,111-i*3,65+i*23-31*s*sin(rot)),1.6,coal)
window(-232);window(-135);window(225,True)
# Torn midnight-blue chart with an eight-point brass wind rose.
cx=-21
box(cx,125,108,110,6,115,'5c361e');box(cx,120,108,105,4,112,'1d2842')
for z in [51,166]:box(cx,118,z,119,8,5,'ad6d38')
for r in [15,31,44,48]:arc(cx,117,109,r,'d49555',.9,0,2*pi,38)
for i in range(16):
 t=i*pi/8
 beam((cx+16*cos(t),116,109+16*sin(t)),(cx+47*cos(t),116,109+47*sin(t)),.55,'bd8248')
 if i%2:continue
 r=30 if i%4==0 else 20
 for s,c in [(-1,'af6231'),(1,'ffcf6a')]:
  face([(cx,114,109),(cx+r*cos(t),114,109+r*sin(t)),(cx+6*cos(t+s*.68),114,109+6*sin(t+s*.68))],c,.14)
for i in range(47):
 x=rand(-48,48);z=rand(-50,50)
 if x*x+z*z>500:bar((cx+x,116,z+109),(cx+x,115,z+109),choice([.55,.9,1.28]),shine,g=.14)
for i in range(9):box(cx+12*i-48,120,50-rand(2,9),11,3,rand(8,22),choice(['7f522e','243044','343240']),tilt=rand(-.18,.18))
# Back-left copper half dome, open toward the camera. Leave broken triangular panes.
px,py,pz=-184,42,186
def dome(a,b):
 return V((px+103*cos(a)*cos(b),py+102*sin(a)*cos(b),pz+84*sin(b)))
for i in range(11):
 a=-.15+i*.348
 for j in range(7):
  b=j*pi/14
  beam(dome(a,b),dome(a,b+pi/14),5.3,choice(['a15b2e','804223','b87a3c']))
  if j in (0,2,4) and i<10:beam(dome(a,b),dome(a+.348,b),4,iron)
  if i<10 and j<5 and rng.random()<.64:
   m=dome(a,b);v=dome(a+.348,b)
   face([m,v,m.lerp(dome(a+.348,b+pi/14),rand(.5,.94))],choice(['68a8b3','b9e0dc','579397','8fbeb9']),.22)
   beam(m,v,1.5,'c5efdc',g=.2)
bar((px,py,pz+81),(px,py,pz+87),12,wood)
for x in [-285,-82]:
 box(x,41,176,10,10,24,wood)
# Exposed service pipe and brass handwheel from the outside.
bar((-313,33,14),(-313,33,153),5.5,'99532c')
beam((-313,33,154),(-285,33,162),10,'ad6f39')
for z in [14,66,124,148]:bar((-313,33,z),(-313,33,z+5),8,iron)
bar((-313,33,65),(-313,11,65),5,gold)
arc(-313,11,65,14,'be5928',3.8,0,2*pi,12)
for i in range(4):beam((-313,11,65),(-313+13*cos(i*pi/2),11,65+13*sin(i*pi/2)),2.2,rim)
emit('Chamber')
# Curved L-shaped mahogany counter. The plan leaves a clear passage to the desk front.
def counter(z,h,c,b=0):
 profile=[(49-b,46),(51-b,32),(59-b,20-b),(72,14-b),(88,12-b),(264+b,12-b),(264+b,57+b),(90+b,57+b),(90+b,113+b),(49-b,113+b)]
 plate(profile,z,h,c)
counter(.8,6,coal,1);counter(6.8,4,rim);counter(10.8,35,wood)
for z,h,c,b in [(11,2,gold,1),(38,3,'a56338',.6),(43,4,umber,2),(47,2,gold,4),(49,5,'6b3623',5),(54,1,'a66638',4)]:
 counter(z,h,c,b)
for x in [84,119,154,189,224,259]:
 box(x,11,26,4,5,29,'b76732')
 for z in [14,36]:box(x,8,z,5,3,3,gold)
for x in [101,136,171,206,241]:
 box(x,11,25,28,3,23,umber)
 box(x,9.3,25,24,1,19,'8b482d')
 for z in [16,34]:box(x,8.2,z,23,1.4,1.1,rim)
for i in range(5):
 x=73-23*cos(pi*i/10);y=33-19*sin(pi*i/10)
 box(x,y,26,4,6,28,choice([gold,rim]),pi*i/10)
for y in [54,82,108]:box(48,y,25,4,4,28,rim)
for i in range(6):box(164,15+i*7,55.25,201,6.9,.65,paint('864929',rand(.88,1.16)))
for x in [48,89]:box(x,83,55.4,1.4,57,.6,gold)
for i in range(15):
 t=i*pi/7.5
 r=12 if i%2==0 else 5
 beam((155,7,25),(155+cos(t)*r,7,25+sin(t)*r),1.7,gold)
hull(161,36,27,211,49,55);hull(71,77,27,45,74,55)
# Ransacked drawer with runners and a loose brass pull.
box(239,6,25,32,5,22,coal);box(239,-8,14,33,36,3,'65351d')
for x in (223,255):box(x,-8,19,3,37,12,rim)
box(239,-25,20,37,4,16,wood);box(239,-27,20,29,1,10,umber)
for x in [234,244]:bar((x,-27,20),(x,-31,20),1.5,gold)
bar((234,-31,20),(244,-31,20),1.4,gold)
for i in range(5):box(237+rand(-5,5),rand(-12,-3),16+i*.7,12,10,.6,'c09861',rand(-.2,.2))
hull(239,-9,15,36,38,28)
# Brass room keys on a scuffed board.
box(109,128,98,114,11,84,iron);box(109,121,98,106,4,77,umber)
for z in (57,96,139):box(109,118,z,113,8,5,rim)
digits=['111101101101111','010110010010111','111001111100111','111001111001111','101101111001001','111100111001111','111100111101111','111001010010010','111101111101111','111101111001111']
for j in range(10):
 x=66+(j%5)*21.25;z=127-41*(j//5)
 box(x,116,z,16,3,12,gold);box(x-1,114,z+5,14,1,1,shine)
 for i,d in enumerate(digits[(j+1)%10]):
  if d=='1':box(x+(i%3-1)*1.6,114,z+(2-i//3)*1.6,1.63,1,1.65,coal)
 bar((x,119,z-11),(x,111,z-11),1.8,'ffc875')
 if j in (2,5,9):continue
 arc(x,110,z-14,3,'ffcd67',1.3,0,2*pi,8)
 box(x,110,z-21,1.5,1.5,10,gold)
 box(x+2,110,z-24,4,1,2,shine)
# Ledger, red ribbon, call bell, shaded green lamp, pension office bookcase.
for i in [-1,1]:
 box(139+10*i,32,57,21,28,2,'5b1b15')
 box(139+10*i,32,59,19,26,3,'e6b873',tilt=.11*i)
 for j in range(6):
  box(139+10*i,22+j*3,60.65,rand(8,16),.7,.22,'8d582b',tilt=.11*i)
box(141,19,61,1.8,25,.7,'a62222');box(141,6,54,2,1.8,15,'bf3323')
for z,r,h,c,rr in [(56,8,2,iron,8),(58,7,1,gold,7),(59,6,5,'e1993e',3),(64,1,2,iron,1),(66,2,1,shine,2)]:
 bar((82,32,z),(82,32,z+h),r,c,12,rr)
for z,r,h,c,rr in [(56,10,2,iron,10),(58,8,3,gold,4),(61,4,5,wood,2),(66,1.7,18,gold,1.7),(84,2,3,shine,4)]:
 bar((199,32,z),(199,32,z+h),r,c,10,rr)
for s in [-1,1]:
 beam((199,32,84),(199+s*14,31,89),2,gold)
 box(199+s*14,30,91,2,12,6,gold)
bar((185,30,92),(213,30,92),7,'2bc878',10,g=.24)
box(199,26,88,28,10,2,'fff3ac',g=.95);box(199,24,95,20,1,1,'b1ffad',g=.45)
for z in [7,38,70,103,136]:box(266,89,z,36,32,4,rim)
for x in [250,282]:box(x,90,70,4,35,134,wood)
spines=['973c21','405342','995537','64362b','344557']
for j in range(4):
 for i in range(5):
  z=10+j*32;h=rand(13,25);x=256+i*5
  box(x,83,z+h/2,4.8,20,h,choice(spines),tilt=rand(-.07,.05))
  for zz in [z+4,z+h-4]:box(x,72.6,zz,4,.9,1.2,gold)
for i in range(4):
 box(240,31,57+i*4,23,14,4,choice(spines),i*.1)
 box(240,31,57+i*4,20,14.4,2,'e6c38c',i*.1)
hull(266,91,67,38,42,134)
# Worn rug with a diamond border, frayed fringe and moth holes.
box(-170,-52,.52,138,116,.46,'682427')
for s in [-1,1]:
 for i,c in [(0,'a3733c'),(4,'bc7642'),(12,'d09c5b'),(15,'9c4831')]:
  box(-170+s*(68-i),-52,.84,1.8,116-2*i,.3,c)
  box(-170,-52+s*(57-i),.84,136-2*i,1.7,.3,c)
 for i in range(11):box(-230+12*i,-52+s*49,.89,5,5,.3,'be703a',pi/4)
 for i in range(50):
  if rng.random()<.73:box(-236+i*2.7,-52+s*59,.6,1.6,rand(3,10),.4,'b78651')
for i in range(8):
 a=i*pi/4
 beam((-170,-52,1),(-170+28*cos(a),-52+28*sin(a),1),3.3,'be7746',.4)
 box(-170+27*cos(a),-52+27*sin(a),1,9,9,.36,'ca8b4f',pi/4)
for i in range(29):
 box(rand(-232,-105),rand(-106,-11),1.32,rand(1,8),rand(2,4),.32,choice(['672127','542225','813a25']))
# Upholstered settee against the west wall. Segmented leather, rolled arms, seams and torn batting.
box(-246,10,10,56,156,12,wood)
for x in [-264,-222]:
 for y in [-53,73]:bar((x,y,1),(x,y,13),3,umber)
box(-269,10,40,14,150,41,'491e25',tilt=-.09)
for i in range(3):
 y=-39+i*49
 box(-244,y,20,47,48,12,'692327');box(-243,y,25,46,46,6,'833230')
 box(-264,y,46,16,48,34,choice(['7d302b','8a3529','762621']),tilt=-.1)
 bar((-265,y-24,62),(-265,y+24,62),4.8,'9c4734')
 for z in [38,54]:
  for yy in [y-13,y+8]:
   bar((-257,yy,z),(-252,yy,z),2.2,'4a201d')
   bar((-253,yy,z),(-251.5,yy,z),1.3,gold)
 for xx in [-234,-254]:box(xx,y,28.5,9,1,.4,'602120')
for y in [-63,83]:
 box(-242,y,26,56,13,23,'71252b')
 bar((-269,y,38),(-211,y,38),8.4,'92372c',10)
 bar((-216,y,38),(-210,y,38),5,umber);bar((-212,y,38),(-209,y,38),3,gold)
for i in range(36):
 y=rand(-49,-20);z=rand(39,59)
 box(-252,y,z,rand(2,5),rand(2,10),rand(3,9),choice(['542721','c28c55','ebc27a','efd698']),pitch=rand(-.4,.4))
for i in range(14):box(-218+rand(-3,3),rand(32,55),rand(15,29),4,7,5,choice(['d7a969','ab6b3a','5b211c']))
hull(-246,10,34,62,161,65)
# One intact chair. Another lies on its side near the broken glass.
def chair(pos,rot,tilt):
 m=Matrix.Rotation(rot,3,'Z')@Matrix.Rotation(tilt,3,'Y')
 def at(x,y,z):return V(pos)+m@V((x,y,z))
 box(*at(0,0,21),30,28,5,'9e5f36',rot,tilt=tilt)
 for x in [-12,12]:
  for y in [-11,11]:
   beam(at(x,y,0),at(x,y,50 if y>0 else 20),3.6,wood)
 for z in [29,42,50]:beam(at(-15,11,z),at(15,11,z),4,rim)
 for x in [-6,0,6]:beam(at(x,11,27),at(x,11,49),2.3,wood)
chair((-163,89,.55),.21,0)
chair((-184,-88,17),-.58,1.57)
hull(-163,89,24,32,32,49,.21);hull(-163,-100,16,53,30,32,-.58)
emit('Furnishings')
# Splinters clustered at the foot of the broken dome. Leave a mostly clear centre aisle.
for i in range(138):
 x,y=choice([(-202,-55),(-237,-106),(-156,43),(-103,80),(-185,105),(-201,-66)])
 x+=rand(-46,44);y+=rand(-34,33)
 z=1.68 if -241<x<-98 and -112<y<7 else .65
 if x<-210 and -70<y<94:continue
 a=rand(0,6.28);l=rand(2,11);d=rand(1,4.8)
 def pt(t,v):return (x+t*cos(a)-v*sin(a),y+t*sin(a)+v*cos(a))
 pp=[pt(-l*.6,0),pt(l*.25,-d*.55),pt(l*.5,d*.5),pt(0,d*.8)]
 plate(pp,z,.52,choice(['417986','377785','9edde0','4ea3ac','6fb4bc']),.08)
 beam((*pp[0],z+.65),(*pp[1],z+.65),.64,'d6ffff',g=.52)
 if i%11==0:
  box(x,y,z+1,4,.68,.5,'f1ffff',g=.75);box(x,y,z+1,.6,3,.5,'e3ffff',g=.6)
for i in range(32):
 x=choice([-272,278])+rand(-7,5);y=rand(-138,101)
 box(x,y,rand(2,4),rand(3,12),rand(2,8),rand(3,7),choice(['8a5a3a','bd974e','815438']),rand(-.7,.7))
emit('Details')
(out/'Geometry.json').write_text(json.dumps(meta,indent=2))
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Observatory.blend'))
