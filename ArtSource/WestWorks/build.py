"""Run with Blender 5 background mode. Products go to Saved/Temp/WestWorks."""
import math, random, sys, json
from pathlib import Path
import bpy
from mathutils import Vector, Matrix
src=Path(__file__).resolve().parent
sys.path.insert(0,str(src))
sys.dont_write_bytecode=True
import surfaces, machinery, millwork, scree, refit, drygrass
w=src.parents[1]/'Saved/Temp/WestWorks'
w.mkdir(parents=True,exist_ok=True)
surfaces.atlas(w)
scree.atlas(w)
drygrass.sheet(w)
surfaces.canvas(w)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
mat=bpy.data.materials.new('M_WestWorks')
mat.use_nodes=True
nodes,links=mat.node_tree.nodes,mat.node_tree.links
p=nodes.get('Principled BSDF')
for suffix,y in [('',260),('_RME',-100)]:
 t=nodes.new('ShaderNodeTexImage')
 t.location=(-650,y)
 t.image=bpy.data.images.load(str(w/('T_WestWorks'+suffix+'.png')))
 t.image.pack()
 t.interpolation='Closest'
 if not suffix:
  links.new(t.outputs['Color'],p.inputs['Base Color'])
  links.new(t.outputs['Color'],p.inputs['Emission Color'])
 else:
  t.image.colorspace_settings.name='Non-Color'
  rgb=nodes.new('ShaderNodeSeparateColor')
  rgb.location=(-285,y)
  links.new(t.outputs[0],rgb.inputs[0])
  for i,v in enumerate(['Roughness','Metallic','Emission Strength']):links.new(rgb.outputs[i],p.inputs[v])
machine=mat.copy()
machine.name='M_WW_Machinery'
nodes,links=machine.node_tree.nodes,machine.node_tree.links
for t in list(nodes):
 if t.type=='TEX_IMAGE':
  tag='_RME' if '_RME' in t.image.name else ''
  t.image=bpy.data.images.load(str(w/('T_WW_Machinery'+tag+'.png')))
  if tag:t.image.colorspace_settings.name='Non-Color'
  t.image.pack()
nm=nodes.new('ShaderNodeTexImage')
nm.image=bpy.data.images.load(str(w/'T_WW_Machinery_N.png'))
nm.image.colorspace_settings.name='Non-Color'
nm.image.pack()
nm.interpolation='Closest'
nm.location=(-742,-498)
split=nodes.new('ShaderNodeSeparateColor')
split.location=(-480,-488)
combine=nodes.new('ShaderNodeCombineColor')
combine.location=(-210,-498)
flip=nodes.new('ShaderNodeMath')
flip.operation='SUBTRACT'
flip.inputs[0].default_value=1
flip.location=(-338,-706)
links.new(nm.outputs[0],split.inputs[0])
for i in [0,2]:links.new(split.outputs[i],combine.inputs[i])
links.new(split.outputs[1],flip.inputs[1])
links.new(flip.outputs[0],combine.inputs[1])
bump=nodes.new('ShaderNodeNormalMap')
bump.location=(14,-528)
links.new(combine.outputs[0],bump.inputs['Color'])
links.new(bump.outputs[0],nodes.get('Principled BSDF').inputs['Normal'])
using_iron=False
iron_meshes={'WaterTower','Tanks','CrawlerConcept','Derrick','PipeRun','Conveyor','Skip'}
def box_uv(sw,pts):
 a=(pts[1]-pts[0]).length
 b=(pts[2]-pts[1]).length
 if sw=='yellow' and max(a,b)>7 and min(a,b)>1.2:sw='deck'
 if sw=='yellow' and min(a,b)<.43:sw='brass' if max(a,b)<3.5 else 'copper'
 if sw=='plate' and min(a,b)<.45:sw='iron'
 if sw not in machinery.regions or sw=='glass':return sw,None
 W,H=machinery.regions[sw][2:]
 coords=[(0,0),(1,0),(1,1),(0,1)]
 if a<b and W>H:
  a,b=b,a
  coords=[(v,1-u) for u,v in coords]
 # Cut stock to size: preserve pixel wear even on narrow beams.
 ratio=a/b*H/W
 sx,sy=min(1,ratio),min(1,1/ratio)
 return sw,[(u*sx,v*sy) for u,v in coords]

V,F,U=[],[],[]
scatter_mat=bpy.data.materials.new('M_WW_Scree')
scatter_mat.use_nodes=True
bsdf=scatter_mat.node_tree.nodes.get('Principled BSDF')
bsdf.inputs['Roughness'].default_value=.93
swatch=scatter_mat.node_tree.nodes.new('ShaderNodeTexImage')
swatch.image=bpy.data.images.load(str(w/'T_WW_Scree.png'))
swatch.image.pack()
swatch.interpolation='Closest'
scatter_mat.node_tree.links.new(swatch.outputs[0],bsdf.inputs['Base Color'])
card=scatter_mat.copy()
card.name='M_WW_DryGrass'
card.node_tree.nodes.get('Image Texture').image=bpy.data.images.load(str(w/'T_WW_DryGrass.png'))
card.node_tree.nodes.get('Image Texture').image.pack()
cut=card.node_tree.nodes.new('ShaderNodeTexImage')
cut.image=bpy.data.images.load(str(w/'T_WW_DryGrass_Mask.png'))
cut.image.pack()
cut.interpolation='Closest'
card.node_tree.links.new(cut.outputs[0],card.node_tree.nodes.get('Principled BSDF').inputs['Alpha'])
sin,cos,tau=math.sin,math.cos,math.tau
rng=random.Random(717)
def poly(points,sw,uv=None):
 if uv is None:uv=[(0,0),(1,0),(1,1),(0,1)]
 F.append(list(range(len(V),len(V)+len(points))))
 V.extend(points)
 mapper=machinery.uv if using_iron else surfaces.uv
 if isinstance(sw,int):mapper=scree.uv
 if sw=='tuft':mapper=lambda t,u,v:(u,v)
 if sw=='strut':
  def mapper(tile,u,v):
   a,b=surfaces.uv('plate',u,v)
   return (a*.5,b*.25) if using_iron else (a,b)
 U.extend([mapper(sw,u,v) for u,v in uv])
def box(x,y,z,a,b,c,t='iron',rot=None):
 pts=[Vector((x,y,z))+(rot@v if rot else v) for v in (Vector((i*a/2,j*b/2,k*c/2)) for k in (-1,1) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)])]
 for face in [(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7),(4,5,6,7),(3,2,1,0)]:
  points=[pts[i] for i in face]
  sw,coords=box_uv(t,points) if using_iron else (t,None)
  if t=='strut':
   l=(points[1]-points[0]).length
   h=(points[2]-points[1]).length
   quad=[(0,0),(1,0),(1,1),(0,1)]
   if l<h:quad=[(v,1-u) for u,v in quad]
   coords=[((1+u*min(108,max(l,h)*47))/110,1-(84+v*24)/110) for u,v in quad]
  poly(points,sw,coords)
def beam(a,b,width,t='iron',depth=None):
 v=Vector(b)-Vector(a)
 box(*((Vector(a)+Vector(b))*.5),width,depth or width,v.length,t,v.to_track_quat('Z','Y').to_matrix())
def tube(a,b,r,t='brass',n=12,r2=None):
 axis=Vector(b)-Vector(a)
 rot=axis.to_track_quat('Z','Y').to_matrix()
 ring=[(cos(tau*i/n),sin(tau*i/n)) for i in range(n)]
 uv=[(.5+.5*x,.5+.5*y) for x,y in ring]
 A,B=[[Vector(o)+rot@Vector((x*radius,y*radius,0)) for x,y in ring] for o,radius in [(a,r),(b,r2 or r)]]
 for i in range(n):
  j=(i+1)%n
  l,h=(i%(n//2))/(n//2), (i%(n//2)+1)/(n//2)
  coords=[(l,0),(h,0),(h,1),(l,1)]
  if using_iron and t in machinery.regions:
   l,h=i/n,(i+1)/n
   if t in ('steel','copper','brass','iron') and axis.length>r*2:
    coords=[(1,l),(1,h),(0,h),(0,l)]
   else:coords=[(l,0),(h,0),(h,1),(l,1)]
  poly([A[i],A[j],B[j],B[i]],t,coords)
 poly(A[::-1],t,uv[::-1]);poly(B,t,uv)
def cyl(x,y,z,r,h,t,n=16,r2=None):
 tube((x,y,z),(x,y,z+h),r,t,n,r2)
def line(points,r,t='copper'):
 millwork.swept(poly,points,r,t)
def wheel(x,y,z,r,teeth=12):
 def disc(d,l,rad,t):tube((x,y-d,z),(x,y-d-l,z),rad,t,20)
 disc(0,.13,r,'iron');disc(.13,.07,.88*r,'wheel');disc(.2,.04,.71*r,'ink')
 for i in range(teeth):
  a=tau*i/teeth
  box(x+r*sin(a),y-.075,z+r*cos(a),r*.28,.18,r*.28,'brass',Matrix.Rotation(a,3,'Y'))
  if i%2==0:beam((x,y-.23,z),(x+r*.75*sin(a),y-.23,z+r*.75*cos(a)),r*.115,'brass')
 disc(.24,.1,r*.29,'brass');disc(.34,.055,r*.14,'steel')
def stack(x,y,z,h,r):
 cyl(x,y,z,r*1.26,h*.17,'iron')
 cyl(x,y,z+h*.16,r,h*.84,'boiler',16,r*.82)
 for i in [.17,.31,.55,.76,.94,1.0]:
  cyl(x,y,z+h*i,r*(1.17-i*.24),h*.028,'copper' if i in [.31,.76] else 'steel')
 for i in [.79,.87]:cyl(x,y,z+h*i,r*.9,h*.055,'white')
 cyl(x,y,z+h*1.029,r*.74,.02,'ink')
def snapped_stack(x,y,z,h,r):
 stack(x,y,z,h*.61,r)
 for j in range(9):
  a=tau*j/12
  high=h*(.04+.033*((5*j)%4))
  box(x+r*.78*sin(a),y+r*.78*cos(a),z+h*.625+high/2,r*.39,r*.12,high,'oxide' if j%3 else 'boiler',Matrix.Rotation(-a,3,'Z'))
def cable(a,b,dip,r=.034):
 prev=Vector(a)
 for j in range(1,13):
  t=j/12
  pt=Vector(a).lerp(Vector(b),t)-Vector((0,0,dip*4*t*(1-t)))
  tube(prev,pt,r,'ink',6)
  prev=pt
def plank(x,y,z,width,height,angle):
 style=0 if width>2.7 else 1 if width>2 else 2 if width>1.6 else 3+round(x/2)%2
 millwork.board(poly,x,y,z,width,height,angle,style)
def rubble(x,y,z,n,spread):
 debris=random.Random(round((x+y)*100))
 for j in range(n):
  a=debris.random()*tau
  d=debris.uniform(.08,1)
  size=(1.45-d)*debris.uniform(.12,.34)
  box(x+cos(a)*spread*d,y+sin(a)*spread*d*.64,z+size*.26,size*1.4,size*.86,size,debris.choice(['brick','coal','iron','ore']),Matrix.Rotation(a,3,'Z')@Matrix.Rotation(.27*j,3,'X'))
def rail(x1,x2,y,z):
 n=max(1,round((x2-x1)/1.1))
 for i in range(n+1):box(x1+(x2-x1)*i/n,y,z+.34,.06,.06,.68,'brass')
 for k in [.32,.66]:box((x1+x2)/2,y,z+k,x2-x1,.065,.055,'brass')
def ladder(x,y,z,h):
 for a in [-.22,.22]:
  box(x+a,y,z+h/2,.065,.082,h,'strut')
  box(x+a,y,z+.077,.119,.135,.158,'iron')
  box(x+a,y+.069,z+h-.181,.087,.192,.106,'brass')
 for a in range(int(h/.26)):tube((x-.239,y-.015,z+.21+a*.26),(x+.239,y-.015,z+.21+a*.26),.031,'steel',8)
def lamp(x,y,z,r=.12):
 cyl(x,y,z,r,.28,'lamp',8)
 cyl(x,y,z+.28,r*1.8,.14,'copper',8,r*.65)
 cyl(x,y,z-.06,r*1.17,.06,'ink',8)
 for j in [-1,1]:box(x+j*r,y-.025,z+.15,.022,.025,.32,'iron')
# Architectural vocabulary. Front faces look toward -Y. All dimensions in metres.
def course(x,y,z,w,d,h,t='wall'):
 # Anchor the bond to real brick courses, including on short piers and returns.
 n=len(U)
 box(x,y,z,w,d,h,t)
 for i,size in enumerate([w,d,w,d]):
  k=n+i*4
  a=min(1,size/2.36)
  b=min(1,h/2.36)
  U[k:k+4]=[surfaces.uv(t,a*u,b*v) for u,v in [(0,0),(1,0),(1,1),(0,1)]]

def masonry(x,y,z,w,d,h,t='wall'):
 nx,ny,nz=[max(1,round(v/2.36)) for v in (w,d,h)]
 a,b,c=w/nx,d/ny,h/nz
 for i in range(nx):
  for j in range(ny):
   if i and j and i<nx-1 and j<ny-1:continue
   for l in range(nz):
    course(x+(i+.5-nx/2)*a,y+(j+.5-ny/2)*b,z+(l+.5)*c,a,b,c,t)

def standard(x,y,z,w,h,lean=0,frayed=True):
 # Each fold and both sides of the cut cloth are physical surfaces.
 tube((x-.62*w,y,z+.62*w*lean),(x+.62*w,y,z-.62*w*lean),w*.042,'brass')
 for s in [-1,1]:
  cyl(x+s*w*.58,y,z-s*w*.58*lean-.065*w,.063*w,.135*w,'amber',8,.032*w)
 n=24
 def corner(i,j):
  u=i/n
  k=j/10
  bottom=.949-.133*(1-abs(2*u-1))
  if frayed:
   bottom-={2:.08,6:.037,7:.12,8:.03,18:.045,19:.16,22:.07}.get(i,0)
  v=k*bottom
  pt=(x+w*(u-.5)+v*lean*h,y-w*(.048*math.sin(5*math.pi*u+.62*v)*(.38+v)+.023+.04*v),z-h*v-w*lean*(u-.5))
  return pt,(u,1-v)
 for i in range(n):
  for j in range(10):
   ps,uv=zip(*(corner(a,b) for a,b in [(i,j+1),(i+1,j+1),(i+1,j),(i,j)]))
   poly(ps,'standard',uv)
   poly([(a,b+.009,c) for a,b,c in ps[::-1]],'standard',uv[::-1])
  if i%4!=1:
   a,b,c=corner(i,10)[0]
   box(a,b,c-.02*w,.014*w,.014*w,(.08+.018*(i%3))*w,'brass')

def arch(x,y,z,r,h,b,d,texture='cargo',steps=19,full=False,broken=(),joints=True):
 # Elliptical radial voussoirs, extruded toward the camera.
 for j in range(steps):
  if j in broken:continue
  def point(t,R,H):return x+R*cos(t),z+H*sin(t)
  span=tau*(1 if full else .5)/steps
  l=span*(j+(.016 if joints else 0))
  u=span*(j+1-(.016 if joints else 0))
  key=not full and j==steps//2 and joints
  q=b*(1.32 if key else 1)
  p=[point(l,r,h),point(l,r+q,h+q),point(u,r+q,h+q),point(u,r,h)]
  fg=[(i,y-d*(1.17 if key else 1),k) for i,k in p]
  bg=[(i,y,k) for i,k in p]
  t=('amber' if key else ('copper' if j%4==1 and texture=='cargo' else texture))
  poly(fg,t);poly(bg[::-1],t)
  for m in range(4):
   n=(m+1)%4
   if m%2 or joints:poly([fg[m],bg[m],bg[n],fg[n]],'ink' if m==3 else t)

def glass(x,y,z,r,h,broken=False,door=False):
 # Recessed black reveal, sill, bars and semicircular fanlight.
 a=z+h
 box(x,y-.035,z+h*.5,r*2+.16,.1,h+.08,'ink')
 tube((x,y-.03,a),(x,y-.095,a),r+.07,'ink',24)
 box(x,y-.105,z+h*.5,r*2,.04,h,'door' if door else 'lit')
 tube((x,y-.09,a),(x,y-.123,a),r,'lit',24)
 arch(x,y,a,r+.061,r+.061,.146,.222,'cargo',13 if r<.7 else 21)
 arch(x,y-.102,a,r-.015,r-.015,.069,.112,'steel',12,joints=False)
 for s in [-1,1]:
  box(x+s*(r+.047),y-.119,z+h/2,.12,.19,h,'iron')
  box(x+s*(r+.104),y-.214,z+h/2,.031,.028,h,'steel')
  box(x+s*(r+.11),y-.113,a,.263,.268,.09,'amber')
 box(x,y-.13,z-.071,r*2+.48,.34,.14,'patch')
 box(x,y-.13,z-.008,r*2+.54,.38,.044,'steel')
 for i in range(1,6):
  ang=i*tau/12
  beam((x,y-.151,a),(x+cos(ang)*r,y-.151,a+sin(ang)*r),.03,'iron')
 arch(x,y-.136,a,.28*r,.28*r,.048,.052,'brass',8,joints=False)
 box(x,y-.17,a,r*2+.08,.107,.087,'iron')
 if door:
  box(x,y-.145,z+h*.5,.076,.069,h,'ink')
  for s in [-1,1]:
   for k in [.18,.79]:
    box(x+s*r*.5,y-.17,z+h*k,r-.025,.083,.119,'iron')
   beam((x+s*r,y-.17,z+.18*h),(x,y-.17,z+.79*h),.093,'steel')
   box(x+s*.117,y-.206,z+h*.43,.067,.13,.227,'brass')
 else:
  for i in [-1,0,1]:box(x+i*r*.5,y-.157,z+h/2,.043,.05,h,'iron')
  for i in range(1,4):box(x,y-.15,z+h*i*.25,r*2,.046,.04,'iron')
  cells=[(1,1),(0,3),(3,2),(0,0),(2,1),(1,2)] if broken else [(2,3)]
  for i,j in cells:
   box(x+r*(-.75+i*.5),y-.135,z+h*(.125+j*.25),.48*r,.012,h*.24,'ink')
  if broken:plank(x,y-.222,z+h*.57,r*2+.28,.193,-.35 if x<-2 else .235)

def girder(a,b,w=.13):
 # Flanged beams in the XZ plane.
 x,y,z=a
 X,Y,Z=b
 L=math.hypot(X-x,Z-z)
 rot=Matrix.Rotation(math.atan2(X-x,Z-z),3,'Y')
 for s in [-1,1]:
  box((x+X)/2+s*w*.43*(Z-z)/L,y,(z+Z)/2-s*w*.43*(X-x)/L,w*.16,w,L,'steel',rot)
 box((x+X)/2,y,(z+Z)/2,w*.8,w*.52,L,'iron',rot)

def balustrade(x1,x2,y,z,h=.84,buckled=False):
 n=max(1,round((x2-x1)/1.12))
 s=(x2-x1)/n
 def top(i):return z+h-(.37 if buckled and i==n else 0)
 for j in range(n+1):
  x=x1+j*s
  t=top(j)
  box(x,y,(z+t)*.5,.088,.107,t-z,'iron')
  for k in [z+.075,t-.05,t+.035]:box(x,y,k,.139,.14,.064,'steel')
  if j==n:continue
  for a in [0,1]:
   beam((x,y,z+.121 if a else t-.115),(x+s,y,top(j+1)-.115 if a else z+.121),.056,'teal' if a else 'steel')
  for k in [.09,.78]:
   beam((x,y,z+.09 if k<.5 else t),(x+s,y,z+.09 if k<.5 else top(j+1)),.072,'steel')
  box(x+s*.5,y-.046,(t+top(j+1)+2*z)*.25,.095,.024,.095,'brass',Matrix.Rotation(.78,3,'Y'))

def gallery(x1,x2,y,z,w=1.02,broken=False):
 l=x2-x1
 x=(x1+x2)/2
 box(x,y-w*.5,z-.125,l,w,.16,'wood')
 box(x,y-w,z-.15,l,.14,.26,'teal')
 for k in [.04,.26]:box(x,y-w,z-k,l,.21,.055,'steel')
 balustrade(x1,x2,y-w,z,buckled=broken)
 for j in range(round(l/1.45)+1):
  i=x1+j*l/round(l/1.45)
  beam((i,y,z-.94),(i,y-w,z-.19),.11,'iron')
  box(i,y-w-.1,z-.16,.12,.058,.33,'steel')
  for k in [.078,.24]:box(i,y-w-.14,z-k,.047,.023,.038,'brass')

def flue(x,y,z,h,r,broken=False):
 # Tapered brick chimney with a black throat, collar rings and broken crown.
 count=max(1,round(h/1.96))
 def radius(i):return r*(1-.32*i/count)
 for i in range(count):
  cyl(x,y,z+i*h/count,radius(i),h/count,'brick' if i==count-1 else 'wall',24,radius(i+1))
  cyl(x,y,z+i*h/count,radius(i)+.027,.057,'iron',24)
 for d,f,b,t in [(.5,.79,.105,'iron'),(.4,.81,.085,'steel'),(.32,.86,.16,'patch'),(.16,.85,.069,'iron'),(.094,.9,.091,'steel')]:
  cyl(x,y,z+h-d,r*f,b,t,24)
 cyl(x,y,z+h,.67*r,.018,'ink',24)
 for j in range(20):
  if broken and j in [0,1,2,14,15,16,17,18,19]:continue
  a=tau*j/20
  b=.125+(.102*(j%4) if broken else 0)
  box(x+.716*r*sin(a),y+.716*r*cos(a),z+h+b*.5,.226*r,.206*r,b,'cargo',Matrix.Rotation(-a,3,'Z'))

def valve(x,y,z,r):
 arch(x,y,z,r,r,.022,.048,'red',16,True,joints=False)
 for j in range(3):
  a=tau*j/6
  beam((x-r*cos(a),y-.02,z-r*sin(a)),(x+r*cos(a),y-.02,z+r*sin(a)),.033,'red')
 tube((x,y-.062,z),(x,y+.22,z),.042,'brass',8)
 tube((x,y-.052,z),(x,y-.081,z),r*.39,'iron',12)
 tube((x,y-.079,z),(x,y-.108,z),r*.26,'brass',6)

def boiler(x,y,z,r,length):
 # Disused horizontal steam receiver, bolted return plate and relief valve.
 tube((x,y,z),(x,y+length,z),r,'boiler',24)
 for a in [0,.22*length,.84*length,length]:
  tube((x,y+a-.047,z),(x,y+a+.047,z),r+.062,'steel',24)
 for d,t,f in [(.069,'ink',.95),(.096,'copper',.83),(.127,'iron',.72)]:
  tube((x,y,z),(x,y-d,z),r*f,t,24)
 for j in range(12):
  a=tau*j/12
  tube((x+r*.79*sin(a),y-.09,z+r*.79*cos(a)),(x+r*.79*sin(a),y-.132,z+r*.79*cos(a)),.035,'amber',6)
 x1=x+.27*r
 line([(x1,y-.12,z),(x1,y-.32,z),(x1,y-.32,z-.89*r)],.061,'steel')
 valve(x1,y-.43,z,.165)
 tube((x-.33*r,y-.12,z+.21*r),(x-.33*r,y-.211,z+.21*r),.135,'gauge',16)
 cyl(x,y+.54*length,z+.81*r,.083,.52,'copper')
 cyl(x,y+.54*length,z+.81*r+.471,.136,.056,'brass')

def pier(x,y,z,h,r=.44):
 masonry(x,y,z,r,r,h,'brick')
 for a,b,c,t in [(0,1.42,.47,'patch'),(.46,1.51,.086,'steel'),(.546,1.33,.1,'iron'),(h-.39,1.17,.15,'patch'),(h-.24,1.4,.1,'steel'),(h-.14,1.52,.113,'teal'),(h-.027,1.43,.069,'steel')]:
  box(x,y,z+a+c/2,r*b,r*b,c,t)

def pinwheel(x,y,z,r,broken=False):
 tube((x,y,z),(x,y-.1,z),r,'ink',32)
 arch(x,y,z,r,r,.152,.23,'cargo',26,True,broken=[3,4] if broken else [])
 arch(x,y-.16,z,r*.89,r*.89,r*.09,.077,'steel',28,True,joints=False)
 arch(x,y-.151,z,r*.32,r*.32,r*.069,.121,'brass',16,True,joints=False)
 for i in range(12):
  if broken and i in (1,2,4):continue
  a=i*tau/12
  beam((x+r*.32*cos(a),y-.18,z+r*.32*sin(a)),(x+r*.94*cos(a+.16),y-.18,z+r*.94*sin(a+.16)),r*.082,'teal' if i%2 else 'steel')
 tube((x,y-.096,z),(x,y-.261,z),r*.12,'brass',10)

def roof(x,y,z,width,depth,rise,ruin=False):
 # Exposed trusses survive beneath the torn standing seam roof.
 r=width/2
 for j in range(5):
  Y=y+depth*j/4
  box(x,Y,z,width,.143,.126,'iron')
  for s in [-1,1]:
   girder((x+s*r,Y,z),(x,Y,z+rise),.158)
   girder((x,Y,z),(x+s*r*.5,Y,z+.5*rise),.096)
  box(x,Y,z+rise/2,.11,.122,rise,'iron')
 for s in [-1,1]:
  rot=Matrix.Rotation(s*math.atan2(rise,r),3,'Y')
  m=4
  cols=max(2,round(depth/1.45))
  for i in range(m):
   X=x+s*r*(i+.5)/m
   Z=z+rise*(1-(i+.5)/m)+.087
   for j in range(cols):
    if ruin and ((s==1 and ((j==1 and i<3) or (j==2 and i>0) or (j==0 and i>=2))) or (s==-1 and i<2 and j==1)):continue
    box(X,y+depth*(j+.5)/cols,Z,math.hypot(r,rise)/m+.003,depth/cols,.094,'shingle',rot)
  box(x+s*r,y+depth/2,z+.038,.168,depth+.23,.216,'teal')
  if not ruin or s<0:girder((x+s*r,y-.077,z+.063),(x,y-.077,z+rise+.063),.173)
 box(x,y+depth/2,z+rise+.142,.17,depth+.24,.209,'steel')
 if ruin:
  beam((x+r*.18,y+.31*depth,z+rise*.72),(x+r*.68,y+.45*depth,z-.56),.124,'copper')
  box(x+r*.64,y+.38*depth,z-.414,r*.51,.964,.103,'shingle',Matrix.Rotation(.66,3,'Y'))

def gable(x,y,z,w,rise,ruin=False):
 # Individually stepped missing courses and a projecting crown.
 for i in range(13):
  a=(i+.5)/13
  b=rise/13
  l=w*(1-a)
  if ruin and i>6:l*=max(.08,1-(i-6)*.143)
  course(x-(.117*i-.69 if ruin and i>6 else 0),y,z+b*(i+.5),l,.29,b+.002,'brick' if i%3 else 'wall')
 for s in [-1,1]:
  if ruin and s>0:continue
  girder((x+s*w*.5,y-.201,z),(x,y-.201,z+rise),.158)
  beam((x+s*w*.46,y-.258,z),(x,y-.258,z+rise-.21),.067,'brass')
 box(x,y-.163,z,w,.277,.117,'teal')

def exhaust(x,y,z,h,broken=False):
 masonry(x,y,z,.859,.859,h,'brick')
 for t,k,a in [('teal',h-.33,.123),('patch',h-.211,.18),('steel',h-.032,.076)]:
  box(x,y,z+k,1.113,1.113,a,t)
 for s in (-1,1):
  H=.36 if broken and s>0 else .833
  cyl(x+s*.211,y,z+h,.135,H,'boiler',12)
  cyl(x+s*.211,y,z+h+H,.167,.071,'steel',12)
  cyl(x+s*.211,y,z+h+H+.071,.116,.021,'ink',12)

def fence(x1,x2,y,z,h):
 n=round((x2-x1)/.195)
 for i in range(n+1):
  x=x1+(x2-x1)*i/n
  b=h*(.77 if i==4 else 1)
  box(x,y,z+b/2,.044,.055,b,'iron')
  cyl(x,y,z+b,.052,.095,'brass',5,.006)
 for k in [.07,.26,.81,.945]:
  box((x1+x2)/2,y,z+h*k,x2-x1+.05,.104,.058,'steel')

def factory():
 # Twin engine halls. The eastern gable has lost its end wall and half its roof.
 masonry(0,.52,-.062,12.74,8.36,.752,'patch')
 masonry(0,.52,.69,12.52,8.12,2.69,'brick')
 box(0,.52,3.407,12.85,8.41,.15,'teal')
 box(0,.52,3.519,12.79,8.39,.075,'steel')
 for x,broken in [(-3.11,False),(3.11,True)]:
  if broken:
   masonry(x,2.214,3.56,6.21,4.73,2.84,'brick')
   masonry(x,-1.854,3.56,6.21,3.43,.53,'wall')
   for i,n in enumerate([10,9,8,9,6,4,3,2,1,1,3,5,3,4,6,5,6,8]):
    course(x-2.922+i*.344,-3.395,4.09+n*.117,.344,.33,n*.234,'wall')
   for X in [x-2.92,x+2.92]:masonry(X,-1.824,4.09,.35,3.51,2.32,'brick')
   for X in [x-2.11,x,x+2.11]:glass(X,-.16,4.06,.49,1.34,True)
   for s in [-1,1]:
    girder((x+2.89*s,-2.87,3.55),(x+2.89*s,-2.87,6.45),.23)
    girder((x+2.89*s,-2.87,6.4),(x,-2.87,3.66),.162)
   for k in range(4):
    box(x+.74*k-1.36,-2.29,4.43+.25*k,3.76,.221,.17,'wood' if k%2 else 'teal',Matrix.Rotation(.55-.36*k,3,'Y'))
   rubble(x,-2.31,4.085,58,1.79)
   cable((x-3,-3.68,6.66),(x+2.98,-3.79,5.65),1.76,.028)
   cable((x-2.97,-3.68,6.65),(x-.11,-3.78,4.239),.96,.018)
  else:
   masonry(x,.52,3.56,6.21,8.12,2.87,'wall')
   for i in [-1,0,1]:
    glass(x+1.903*i,-3.546,3.971,.594,1.549,i==-1)
   gable(x,-3.571,6.43,6.22,2.08)
   pinwheel(x,-3.719,7.041,.611,True)
   for s in [-1,1]:
    pier(x+1.063*s,-3.674,3.545,4.292,.293)
    box(x+s*2.026,-3.66,6.22,1.619,.321,.144,'teal')
    for j in range(7):box(x+s*(1.34+j*.232),-3.689,6.094,.123,.212,.161,'patch')
  roof(x,-3.609,6.462,6.22,8.27,2.102,broken)
  gable(x,4.582,6.431,6.22,2.08)
 for x in [-6.218,0,6.218]:
  pier(x,-3.582,0,6.864 if x<5 else 5.391)
  for i in [.78,3.27]:box(x,-3.64,i,.618,.574,.107,'steel')
 for x in [-4.961,-2.957,2.977,4.991]:glass(x,-3.547,.819,.613,1.273,x<0)
 glass(0,-3.569,.195,1.172,1.871,door=True)
 for x in [-1.588,1.61]:
  pier(x,-3.622,0,3.395,.341)
 for s in [-1,1]:
  for j in range(5):
   box(6.29*s,-3.31+1.908*j,3.169,.315,.318,6.32,'brick')
  for j in range(4):
   y=-2.35+j*1.907
   box(s*6.28,y,1.76,.162,1.19,1.73,'grate')
   for z in [.849,2.611]:box(s*6.277,y,z,.254,1.344,.123,'steel')
 gallery(-6.14,.747,-3.617,3.62,1.19,True)
 gallery(3.96,6.122,-3.617,3.62,1.19)
 girder((.72,-4.786,3.53),(2.94,-4.786,2.37),.19)
 for i in range(5):
  box(.91+i*.37,-4.2,3.464-i*.196,.297,1.18,.097,'wood',Matrix.Rotation(.484,3,'Y'))
 standard(-.395,-4.985,4.29,1.084,1.812,.067)
 flue(-5.058,1.978,5.83,6.004,.784)
 flue(1.613,2.68,5.03,5.481,.608,True)
 exhaust(-1.44,-1.071,6.377,2.177,True)
 exhaust(5.415,2.073,5.994,1.795)
 for i in range(2):
  x=-5.17+i*1.56
  boiler(x,-4.644,1.084,.671,1.169)
  box(x,-4.179,.259,1.296,1.186,.48,'patch')
 cable((-6.24,-4.913,3.36),(-1.325,-4.913,3.291),.731,.028)
 rubble(-2.21,-4.15,0,22,.63)
 rubble(2.43,-4.21,0,42,1.119)
 floor_z=min(v[2] for v in V)
 for i in range(2):
  x=5.349-i*.394
  left=3.25+i*.34
  ht=2.414-i*.349
  line([(x,-3.953,.054),(x,-3.953,ht),(left,-3.953,ht),(left,-3.953,.054)],.109,'copper' if i else 'steel')
  for foot in (x,left):
   cyl(foot,-3.953,floor_z,.164,.112-floor_z,'iron',20)
   cyl(foot,-3.953,.106,.166,.035,'brass',20)
  valve(x,-4.12,.895+i*.555,.177)
  tube((x,-4.172,.895+i*.555),(x,-4.206,.895+i*.555),.049,'brass',8)
 ladder(5.858,-4.992,floor_z+.002,3.648-floor_z)
 plank(.04,-3.846,1.14,2.85,.335,.274)
 plank(-.01,-3.889,1.872,2.49,.299,-.136)

def foundry():
 masonry(0,.439,-.089,6.221,2.741,.772,'patch')
 masonry(0,.439,.683,6.132,2.731,3.47,'wall')
 for x in [-3.009,-1.098,1.098,3.009]:pier(x,-.973,0,4.609 if x<2 else 3.924,.322)
 for i in [-1,0,1]:
  glass(i*1.996,-.935,.77,.607,1.846,i<0,i==0)
 box(0,.445,3.837,6.277,2.893,.198,'teal')
 for i in range(25):
  if i not in [16,17,18,20]:box(i*.239-2.87,-.991,3.639,.136,.246,.21,'patch')
 gable(0,-.974,4.114,6.046,1.976,True)
 pinwheel(-.282,-1.138,4.778,.541,True)
 roof(0,-1,4.181,6.326,2.81,2.086,True)
 flue(-2.211,.879,3.816,4.236,.611)
 flue(1.451,.926,3.61,2.393,.469,True)
 for i in [-1,1]:
  box(i*2.273,-1.342,.214,1.158,.921,.42,'brick')
  boiler(i*2.273,-1.682,.932,.493,.85)
  line([(i*2.402,-1.368,1.283),(i*2.402,-1.368,3.297),(i*.962,-1.368,3.297),(i*.962,-1.368,2.937),(i*.962,-1.062,2.937)],.094)
 cable((-3.037,-1.435,3.531),(1.023,-1.435,3.183),.671,.021)
 plank(.16,-1.214,1.271,1.843,.246,-.428)
 rubble(.78,-1.43,.04,35,.788)


def dozer():
 # Layered tread shoes and rollers, hydraulic tilt blade and canopy
 for s in [-1,1]:
  y=s*2.53
  box(-.81,y,1.45,6.8,1.48,2.64,'ink')
  for a in [-4.2,2.58]:
   tube((a,y-.76,1.45),(a,y+.76,1.45),1.39,'tread',16)
   for k in range(-3,4):
    ang=k*tau/16
    box(a+(-1 if a<0 else 1)*1.395*cos(ang),y,1.45+1.395*sin(ang),.18,1.69,.49,'steel',Matrix.Rotation(ang if a<0 else -ang,3,'Y'))
  for j in range(14):
   for z in [.09,2.8]:box(j*.5-4.1,y,z,.44,1.7,.18,'tread')
  for a in [-4.2,2.58,-2.47,-.8,.88]:
   r=1.11 if a in [-4.2,2.58] else .75
   z=1.43 if r>1 else 1.04
   for d,t,v in [(.82,'iron',1),(.9,'brass',.82),(.98,'oxide',.68),(1.05,'steel',.31)]:
    tube((a,y+s*(d-.1),z),(a,y+s*d,z),r*v,t,16 if v>.5 else 8)
  box(-.8,y,3.05,9.3,1.89,.32,'yellow')
  box(-.82,y+s*.91,3.06,8.87,.14,.2,'stripe')
  beam((-.87,y+s*.98,1.95),(4.67,y+s*.98,1.43),.32,'oxide')
  tube((1.2,y,3.77),(2.82,y,3.22),.23,'iron')
  tube((2.82,y,3.22),(4.88,y,2.54),.15,'steel')
  box(2.94,y*.65,4.39,1.45,.31,.78,'grate')
  tube((3.5,s*1.65,4.97),(3.82,s*1.65,4.97),.25,'lamp')
 for s in (-1,1):
  for a in [-4.2,2.58,-2.47,-.8,.88]:
   radius,z=(.657,1.43) if a in [-4.2,2.58] else (.427,1.04)
   for j in range(8):
    X=a+radius*sin(j*tau/8)
    Z=z+radius*cos(j*tau/8)
    tube((X,3.492*s,Z),(X,3.571*s,Z),.065,'steel',6)
  for x in [-5.287,-3.92,-2.056,.017,1.956,3.671]:
   box(x,s*2.581,3.219,.076,1.787,.033,'iron')
  for z in [3.501,4.813]:
   box(1.874,s*1.657,z,3.509,.073,.084,'iron')
 box(-.55,0,2.5,8.53,4.9,1.76,'oxide')
 box(-3.77,0,3.83,3.16,4.37,1.31,'yellow')
 box(1.8,0,4.2,3.84,3.29,1.85,'yellow')
 box(3.75,0,4.14,.16,2.8,1.53,'grate')
 box(-1.78,0,4.13,3.58,3.86,1.69,'plate')
 box(-1.78,0,5.94,3.36,3.72,2.31,'glass')
 for x in [-3.5,-1.93,-.04]:
  for y in [-1.93,1.93]:box(x,y,5.84,.18,.21,2.55,'brass')
 for s in [-1,1]:
  box(-1.78,s*1.94,4.81,3.68,.16,.18,'ink')
  box(-1.75,s*2.005,4.17,1.29,.12,1.01,'teal')
  standard(-1.75,s*2.187,4.866,.865,1.401,.046)
  for j in range(6):
   box(.458+j*.34,s*1.681,4.276,.116,.099,.759,'iron',Matrix.Rotation(.162,3,'Y'))
  for j in range(5):
   box(-4.729+j*.491,s*2.216,3.595,.095,.088,.103,'steel')
  for j in range(10):
   box(-4.479+j*.789,s*3.441,2.675,.484,.076,.096,'teal')
  tube((.07,s*1.868,4.782),(3.52,s*1.868,4.782),.077,'steel')
  for j in range(3):
   tube((.19+j*1.391,s*1.868,4.782),(.29+j*1.391,s*1.868,4.782),.124,'brass')
  box(-4.36,s*2.22,4.12,1.42,.14,.56,'stripe')
  line([(-3.74,s*2.9,3.28),(-3.74,s*2.9,4.48),(-2.58,s*2.9,4.48),(-2.58,s*2.9,3.28)],.067)
 box(-1.78,0,7.14,4.04,4.55,.35,'yellow')
 box(-1.78,0,7.4,3.63,4.22,.19,'plate')
 stack(.83,1.04,5.1,2.61,.32)
 cyl(1.65,-.99,5.12,.25,1.15,'copper')
 cyl(1.65,-.99,6.26,.43,.28,'steel')
 lamp(-2.4,1,7.61,.23)
 for i in range(3):box(5.06+abs(1-i)*.37,0,.71+i*1.18,.54,7.04,1.44,'yellow' if i else 'steel',Matrix.Rotation((i-1)*.29,3,'Y'))
 box(5.66,0,.24,.67,7.08,.36,'steel')
 box(5.48,0,3.76,.39,7.04,.27,'stripe')
 for j in range(-3,4):box(5.42,j,1.76,.16,.14,2.62,'brass')
 for s in [-1,1]:box(5.19,3.45*s,1.94,1.48,.19,3.69,'oxide')
 for s in [-1,1]:
  # Missing side pane, torn gasket, and the two severed leads.
  box(-1.02,1.877*s,5.94,1.57,.022,2.04,'ink')
  for j in range(4):
   box(-1.68+.155*j,1.907*s,5.01+.076*(3-j),.16,.025,.14+.152*(3-j),'glass')
  cable((-1.81,2.05*s,6.89),(-.04,2.05*s,5.27),1.26,.045)
  cable((1.58,1.69*s,4.9),(3.55,1.69*s,4.22),1.47,.067)
 box(1.99,.03,5.28,1.24,1.69,.15,'oxide',Matrix.Rotation(-.23,3,'Y'))
 rubble(4.57,-2.1,.15,34,1.18)

def tower():
 # Four steel columns, flanged shoes and offset braces. The tie plates hide
 # the bolted crossing, and the two diagonals sit on opposite planes.
 for x in (-1.07,1.07):
  for y in (-1.07,1.07):
   box(x,y,.255,.53,.53,.51,'patch')
   box(x,y,.543,.559,.559,.077,'iron')
   box(x,y,.592,.464,.464,.039,'brass')
   box(x,y,2.01,.291,.284,2.86,'strut')
   for s in [-1,1]:
    box(x+s*.139,y,2.01,.045,.324,2.87,'steel')
    for t in [-1,1]:
     cyl(x+s*.188,y+t*.184,.61,.038,.051,'brass',6)
   for z in [.712,3.291]:
    box(x,y,z,.401,.388,.221,'iron')
    box(x,y,z+.097,.43,.421,.048,'brass')
    for s in [-1,1]:
     tube((x,y+s*.17,z),(x,y+s*.218,z),.061,'brass',8)
     tube((x+s*.17,y,z),(x+s*.218,y,z),.061,'brass',8)
   # One opposing pair on each face with a gap for a central tie.
   a=y+(.083 if x>0 else -.083)
   b=x+(.083 if y<0 else -.083)
   beam((x,a,.71),(-x,a,3.28),.156,'strut',.121)
   beam((b,y,.71),(b,-y,3.28),.128,'strut',.15)
   beam((x,y,2.731),(x*.33,y,3.47),.136,'strut')
 for side in [-1,1]:
  box(0,side*1.07,1.995,.335,.332,.319,'iron')
  box(side*1.07,0,1.995,.331,.334,.319,'iron')
  tube((0,side*1.224,1.995),(0,side*1.271,1.995),.094,'brass',8)
  tube((side*1.222,0,1.995),(side*1.27,0,1.995),.09,'brass',8)
  for z in [3.42,3.718]:
   box(0,side*1.642,z,3.389,.089,.069,'steel')
   box(side*1.64,0,z,.084,3.232,.068,'steel')
  box(0,side*1.614,3.564,3.318,.119,.239,'strut')
  box(side*1.614,0,3.564,.119,3.18,.239,'strut')
 box(0,0,3.58,3.21,3.21,.32,'grate')
 cyl(0,0,3.72,1.34,3.15,'cistern',48,1.51)
 for h in [3.84,4.65,5.95,6.79]:
  cyl(0,0,h,1.4+(h-3.8)*.056,.137,'iron',48)
  cyl(0,0,h+.106,1.424+(h-3.8)*.056,.034,'brass',48)
  for j in range(20):
   r=1.409+(h-3.8)*.056
   box(r*sin(j*tau/20),r*cos(j*tau/20),h+.058,.055,.055,.054,'steel',Matrix.Rotation(-j*tau/20,3,'Z'))
 cyl(0,0,6.94,1.69,.79,'cone',48,.29)
 cyl(0,0,7.69,.35,.127,'iron',24)
 cyl(0,0,7.802,.372,.047,'brass',24)
 cyl(0,0,7.845,.284,.027,'ink',24)
 # The standpipe runs into the cistern above and returns to ground below.
 line([(.3,-1.19,5.26),(.3,-1.89,5.26),(.3,-1.89,.64),(.3,-.96,.64),(.3,-.96,-.021)],.16)
 tube((.3,-1.25,5.26),(.3,-1.513,5.26),.332,'iron',20)
 tube((.3,-1.485,5.26),(.3,-1.542,5.26),.296,'brass',20)
 cyl(.3,-.96,-.035,.337,.178,'iron',20)
 cyl(.3,-.96,.127,.305,.039,'brass',20)
 for j in range(8):
  x=.3+.256*cos(j*tau/8)
  z=5.26+.256*sin(j*tau/8)
  tube((x,-1.535,z),(x,-1.572,z),.038,'steel',6)
 tube((.3,-1.938,1.773),(.3,-2.13,1.773),.122,'brass')
 valve(.3,-2.173,1.773,.27)
 tube((.3,-2.208,1.773),(.3,-2.25,1.773),.065,'brass',8)
 for s in [-1,1]:
  x=-.974+s*.254
  box(x,-1.836,2.24,.065,.087,4.525,'strut')
  box(x,-1.836,.052,.131,.141,.172,'iron')
  for h in [.744,2.135,3.576,4.098]:
   box(x,-1.752,h,.089,.268,.104,'brass')
 for j in range(16):
  z=.252+j*.265
  tube((-1.234,-1.866,z),(-.715,-1.866,z),.035,'steel',10)
 for x1,x2 in [(-1.6,-1.232),(-.72,.114),(.486,1.59)]:
  rail(x1,x2,-1.59,3.76)
 for x in [-1.599,1.599]:
  for y in [-.54,.51,1.585]:box(x,y,4.078,.07,.066,.726,'strut')
  for z in [4.079,4.424]:box(x,0,z,.074,3.232,.078,'strut')
  for y in [-1.581,1.582]:box(x,y,4.452,.114,.109,.088,'brass')
 rail(-1.6,1.598,1.601,3.76)
def tanks():
 for i,x in enumerate([-2.55,0,2.55]):
  h=[6.86,7.79,5.26][i]
  cyl(x,0,0,1.23,.57,'iron')
  cyl(x,0,.53,1.16,h-.64,['v_red','v_green','v_dark'][i],48)
  for z in [.54,1.12,h*.5,h-1,h-.23]:
   cyl(x,0,z,1.208,.14,'iron',48)
   cyl(x,0,z+.107,1.223,.033,'steel',48)
   for j in range(16):
    a=tau*j/16
    box(x+1.218*sin(a),1.218*cos(a),z+.062,.052,.056,.051,'brass',Matrix.Rotation(-a,3,'Z'))
  for j in range(6):
   a=tau*j/6
   beam((x+1.026*sin(a),1.026*cos(a),h+.02),(x+.545*sin(a),.545*cos(a),h+.418),.063,'copper')
  cyl(x,0,h-.13,1.21,.44,'boiler',16,.69)
  cyl(x,0,h+.31,.37,.25,'brass')
  line([(x-.51,-1,1.44),(x-.51,-1.28,1.44),(x-.51,-1.28,h-1.37),(x-.51,-.94,h-1.37)],.097)
  tube((x+.24,-1,h*.67),(x+.24,-1.27,h*.67),.29,'gauge')
  tube((x+.24,-1.086,h*.67),(x+.24,-1.241,h*.67),.345,'brass',24)
  valve(x-.51,-1.403,2.104+.172*i,.19)
  box(x+.38,-1.109,h*.36,.51,.23,.32,'iron')
  box(x+.38,-1.234,h*.36,.427,.024,.185,'stripe')
 line([(-2.56,0,7.23),(-2.56,0,8.42),(2.56,0,8.42),(2.56,0,5.76)],.135)
def crane():
 box(0,0,.45,2.58,2.92,.9,'iron')
 cyl(0,0,.89,1.42,.56,'stripe')
 box(0,0,2.16,2.12,2.26,1.44,'oxide')
 box(.39,-.38,3.29,1.42,1.64,1.24,'glass')
 box(.39,-.38,3.99,1.72,1.83,.19,'yellow')
 box(-1.25,0,2.5,.69,2.19,1.61,'grate')
 wheel(-.48,-1.26,2.14,.54,10)
 for y in [-.94,.94]:
  for dx in [0,.76]:
   beam((-.98+dx,y,3.05),(3.03+dx,y,7.08),.16,'yellow')
  for i in range(6):
   a=-.98+i*.667
   beam((a,y,3.06+i*.67),(a+.76,y,3.06+i*.67),.104,'steel')
   beam((a+.76,y,3.06+i*.67),(a+.66,y,3.73+i*.67),.104,'brass')
  beam((-1.65,y,3.08),(-1.35,y,6.03),.16,'yellow')
  tube((-1.35,y,6.03),(3.56,y,7.14),.045,'ink',6)
  tube((-1.35,y,6.03),(.17,y,3.13),.054,'ink',6)
 box(-1.35,0,6.03,.3,2.19,.3,'steel')
 tube((3.6,-1.21,7.02),(3.6,1.21,7.02),.29,'copper')
 cable((3.6,-.17,7),(3.34,-.22,3.92),.34)
 cable((3.6,.17,7),(3.83,.18,5.13),.53)
 box(3.34,-.22,3.86,.53,.62,.46,'stripe',Matrix.Rotation(-.36,3,'Y'))
 line([(3.34,-.22,3.65),(3.42,-.22,3.13),(3.91,-.22,3.26),(3.98,-.22,3.51)],.081,'steel')

def gantry():
 # The lowest point of the centre arch is well above the playable route.
 for s in (-1,1):
  x=s*3.938
  masonry(x,-.523,-.125,1.104,1.994,3.948,'brick')
  pier(x,-1.626,-.075,4.303,.667)
  for k in [.654,2.453,3.687]:
   box(x,-.664,k,1.273,2.155,.167,'patch')
  line([(s*4.361,-1.751,.19),(s*4.361,-1.751,4.339),(s*3.366,-1.751,4.339),(s*3.366,-.123,4.339)],.094)
  valve(s*4.361,-1.892,2.01,.181)
  for d in [0,1]:
   box(s*(3.413+.165*d),-1.551,1.237,.145,.403,2.489,'teal' if d else 'steel')
  fence(min(s*4.517,s*6.761),max(s*4.517,s*6.761),-1.425,1.401,1.818)
  masonry(s*5.642,-1.325,.106,2.363,.549,1.312,'brick')
  box(s*5.626,-1.322,1.427,2.403,.64,.131,'patch')
  pier(s*6.812,-1.332,.066,3.501,.535)
  for j in range(4):
   X=s*(.443+.824*j)
   masonry(X,-.539,3.715-.068*j*j,.841,1.842,1.031+.068*j*j,'wall')
  rubble(s*4.003,-2.057,.006,31,.44)
 arch(0,-.06,2.437,3.372,1.142,.449,1.589,'cargo',33)
 arch(0,-1.516,2.437,3.297,1.067,.109,.247,'steel',33,joints=False)
 arch(0,-1.533,2.437,3.833,1.599,.104,.202,'patch',33,joints=False)
 for j in range(6):
  box(2.96+.219*j,-.71,4.92+.053*(j%3),.211,.293,.218,'cargo',Matrix.Rotation(j*.247,3,'Y'))
 box(0,-.396,4.724,8.434,2.46,.157,'teal')
 for i in range(-13,14):box(i*.301,-1.466,4.528,.157,.297,.194,'patch')
 balustrade(-3.922,-1.244,-1.534,4.788,buckled=True)
 balustrade(.97,3.944,-1.534,4.788)
 cable((-3.938,-1.936,4.121),(-.737,-1.898,4.53),1.039,.029)
 cable((.762,-1.926,4.512),(3.941,-1.934,4.076),.594,.021)
 standard(.012,-1.966,5.188,1.319,2.197,.016)
 # Counterweight house and stacks set back into the cliff above the tunnel.
 masonry(-1.592,1.948,4.297,6.711,3.419,3.854,'brick')
 for i in [-1,0,1]:glass(-1.592+i*2.016,.232,5.431,.588,1.661,i!=1)
 for i in [-3,-1,1,3]:pier(-1.592+i*1.037,.194,4.621,3.931,.315)
 roof(-1.592,.132,8.137,6.752,3.692,2.072,True)
 gable(-1.592,.127,8.175,6.601,2.063,True)
 pinwheel(-1.943,-.031,8.779,.48,True)
 flue(-4.207,2.277,7.92,5.311,.641)
 flue(-5.511,1.783,4.092,6.927,.531,True)
 for x in [2.13,4.868]:
  girder((x,.315,4.367),(x,.315,7.021),.219)
  girder((x,.315,7.016),(6.998-x,.315,4.881),.158)
 gallery(1.792,5.001,.296,7.014,.904,True)
 for i in range(2):
  flue(3.018+1.744*i,2.369,4.371,5.348-1.098*i,.567,i==0)
  line([(2.342+i*.329,-.124,4.861),(2.342+i*.329,-.124,7.602+i*.228),(3.026+i*1.713,-.124,7.602+i*.228),(3.026+i*1.713,2.343,7.602+i*.228)],.088,'steel' if i else 'copper')
 cable((1.533,-.062,8.41),(4.843,-.682,7.524),1.261,.026)


def track():
 for i in range(10):
  y=-1.8+i*.4
  box(0,y,.044,1.34,.16,.088,'wood')
  for x in [-.443,.443]:box(x,y,.086,.216,.17,.044,'iron')
 for x in [-.443,.443]:
  box(x,0,.125,.075,4,.096,'steel')
  box(x,0,.182,.112,4,.03,'white')
def cart():
 for x in [-.44,.44]:
  for y in [-.54,.54]:
   tube((x-.09,y,.408),(x+.09,y,.408),.21,'ink')
   tube((x-.097,y,.408),(x+.097,y,.408),.14,'brass')
 for s in [-1,1]:
  for x in [-.427,0,.427]:
   beam((x,s*.714,.717),(x,s*.986,1.481),.074,'steel')
   for k in range(3):box(x,s*(.83+.073*k),.921+.201*k,.047,.062,.047,'brass')
  for y in [-.54,.54]:tube((s*.555,y,.408),(s*.619,y,.408),.08,'steel',8)
 box(0,0,.63,1.15,1.78,.22,'iron')
 for i in range(3):
  box(0,0,.85+i*.25,1.04+.14*i,1.5+.17*i,.27,'oxide' if i==1 else 'plate')
 box(0,0,1.48,1.49,1.99,.13,'brass')
 box(0,0,1.56,1.32,1.82,.07,'ink')
 for s in [-1,1]:
  box(0,s*.96,1.32,1.29,.07,.17,'stripe')
  for y in [-.62,0,.62]:beam((.49*s,y,.66),(.72*s,y,1.52),.076,'iron')
 for j in range(32):
  x,y=rng.uniform(-.5,.5),rng.uniform(-.69,.69)
  box(x,y,1.76-.38*(x*x+y*y),.29,.36,.29,rng.choice(['coal','ore','iron']),Matrix.Rotation(j,3,'X')@Matrix.Rotation(j*.3,3,'Z'))
def belt():
 for y in [-1.6,0,1.6]:
  for x in [-.49,.49]:
   box(x,y,.68,.108,.17,1.36,'iron')
   box(x,y,.1,.26,.35,.2,'boiler')
  beam((-.49,y,.14),(.49,y,1.11),.09,'copper')
  box(0,y,1.05,1.29,.22,.21,'brass')
 for x in [-.56,.56]:
  box(x,0,1.21,.12,4,.32,'teal')
  for j in range(6):
   beam((x,-2+j*.666,.54),(x,-1.334+j*.666,1.119),.054,'steel')
   beam((x,-2+j*.666,1.119),(x,-1.334+j*.666,.54),.051,'iron')
  box(x,0,.54,.076,4,.083,'teal')
  for y in [-1.2,1.2]:box(x*1.12,y,1.21,.04,.81,.16,'stripe')
 for i in range(12):
  y=-2+(i+.5)/3
  tube((-.61,y,1.27),(.61,y,1.27),.135,'steel',8)
  if i in (4,5):continue
  box(0,y,1.436,1.04,.315,.077,'tread')
  if i%3==0:box(0,y,1.511,1.04,.062,.09,'brass')
  for j in range(rng.randrange(1,4) if i not in (3,6,7,9,10) else 0):
   box(rng.uniform(-.33,.33),y,1.58,.24,.24,.22,rng.choice(['coal','iron','ore']),Matrix.Rotation(i*j,3,'Y'))
 rubble(.72,-.56,.055,19,.58)
 cable((.61,-1.2,1.22),(.61,.9,1.21),.91)
def elbow_run(reach,z,t):
 # Curved returns with packed seals and individual joint collars.
 line([(-reach,0,-.12),(-reach,0,z),(reach,0,z),(reach,0,-.12)],.205,t)
 for s in (-1,1):
  cyl(s*reach,0,.056,.269,.108,'iron',20)
  cyl(s*reach,0,.135,.267,.036,'brass',20)
def pipes():
 for x in [-3.61,0,3.61]:
  for z in [1.46,2.35]:
   box(x,0,z,.28,1.08,.16,'strut')
  for y in [-.41,.41]:box(x,y,1.24,.17,.17,2.48,'strut')
  box(x,0,.3,.57,1.35,.6,'brick')
 elbow_run(3.142,1.79,'copper')
 elbow_run(4,2.65,'steel')
 wheel(0,-.27,1.79,.33,8)


kit=[]
def assemble(name,generate,pos,angle=0):
 global using_iron
 using_iron=name in iron_meshes
 V.clear();U.clear();F.clear()
 generate()
 refit.fit(name,box,tube,beam,line,cyl,valve)
 mesh=bpy.data.meshes.new('SM_WW_'+name)
 mesh.from_pydata(V,[],F)
 mesh.materials.append(card if name.startswith('DryGrass') else scatter_mat if name.startswith(('Shale','Scrub')) else machine if using_iron else mat)
 mesh.update()
 uv=mesh.uv_layers.new(name='Atlas')
 for j,tex in enumerate(U):uv.data[j].uv=tex
 ob=bpy.data.objects.new(mesh.name,mesh)
 scene.collection.objects.link(ob)
 bpy.ops.object.select_all(action='DESELECT')
 ob.select_set(True)
 bpy.context.view_layer.objects.active=ob
 bpy.ops.object.mode_set(mode='EDIT')
 bpy.ops.mesh.select_all(action='SELECT')
 bpy.ops.mesh.remove_doubles(threshold=.00001)
 bpy.ops.object.mode_set(mode='OBJECT')
 mesh.uv_layers.new(name='Lightmap',do_init=False)
 mesh.uv_layers.active_index=1
 bpy.ops.object.mode_set(mode='EDIT')
 bpy.ops.mesh.select_all(action='SELECT')
 bpy.ops.uv.smart_project(angle_limit=math.radians(65),island_margin=.003)
 bpy.ops.mesh.quads_convert_to_tris(quad_method='BEAUTY',ngon_method='BEAUTY')
 bpy.ops.object.mode_set(mode='OBJECT')
 mesh.uv_layers.active_index=0
 mesh.uv_layers[0].active_render=True
 bpy.context.view_layer.update()
 # Match the six original local spaces so the map keeps its saved transforms and collision.
 original={'OreMill':(9.0012,6.7214,8),'Foundry':(6.7614,3.878,8),'CrawlerConcept':(12.0098,7.0788,8),'WaterTower':(3.4,4.4836,8),'Tanks':(7.5761,2.8364,8),'Derrick':(4.0759,2.7414,5)}
 if name in original:
  origin=[min(v.co[k] for v in mesh.vertices) for k in range(3)]
  size=list(ob.dimensions)
  for v in mesh.vertices:
   for k in range(3):v.co[k]=((v.co[k]-origin[k])/size[k]-(.5 if k<2 else 0))*original[name][k]
  mesh.update()
  bpy.context.view_layer.update()
 kit.append(dict(name=mesh.name,dimensions=list(ob.dimensions),tris=len(mesh.polygons)))
 bpy.ops.export_scene.fbx(filepath=str(w/(mesh.name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=True,add_leaf_bones=False)
 if name in ['OreMill','Derrick']:
  factor=1.5
  ob.scale=(factor,)*3
 ob.location=pos
 ob.rotation_euler.z=math.radians(angle)
 return ob

assemble('OreMill',factory,(-7,6,0))
assemble('Foundry',foundry,(6.6,6,0))
assemble('CrawlerConcept',dozer,(-12,-9,0),-16)
assemble('WaterTower',tower,(12,6,0))
assemble('Tanks',tanks,(-5,12,0))
assemble('Derrick',crane,(1,8,0))
assemble('PipeRun',pipes,(18,6,0))
assemble('Portal',gantry,(8,-7.1,0))
for name,fn,x,count in [('Rail',track,5.68,3),('Conveyor',belt,10.66,3),('Skip',cart,5.68,2)]:
 ob=assemble(name,fn,(x,-8 if name!='Skip' else -11,0))
 for j in range(1,count):
  clone=ob.copy()
  scene.collection.objects.link(clone)
  clone.location.y-=j*(4 if name!='Skip' else 2.36)
for j in range(3):
 assemble('Shale'+str(j+1),lambda: scree.stones(poly,j),(j*1.4,-2,0))
for j in range(2):
 assemble('Scrub'+str(j+1),lambda: scree.tuft(poly,j),(j*1.4,-2.65,0))
 assemble('DryGrass'+str(j+1),lambda: drygrass.fan(poly,j),(j*1.4,-3.4,0))
(w/'kit.json').write_text(json.dumps(kit,indent=2))
bpy.ops.mesh.primitive_plane_add(size=280,location=(0,0,-.01))
floor=bpy.context.object
floor.name='Preview sand'
sand=bpy.data.materials.new('Preview sand')
sand.diffuse_color=(.049,.038,.044,1)
floor.data.materials.append(sand)
scene.world=bpy.data.worlds.new('Haze')
scene.world.color=(.3,.39,.54)
def light(t,pos,aim,col,power,r):
 d=bpy.data.lights.new(t,t)
 o=bpy.data.objects.new(t,d)
 scene.collection.objects.link(o)
 o.location=pos
 o.rotation_euler=(Vector(aim)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
 d.energy=power;d.color=col
 if t=='SUN':d.angle=r
 else:d.size=r
light('SUN',(-14,-23,26),(0,0,0),(1,.82,.64),3.35,.055)
light('AREA',(9,-14,14),(1,0,0),(.61,.81,1),2100,12)
light('AREA',(3,14,17),(1,0,4),(1,.64,.41),4100,11)
bpy.ops.object.camera_add(location=(7,-49,24))
cam=scene.camera=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=42
cam.rotation_euler=(Vector((.5,-3,4.2))-cam.location).to_track_quat('-Z','Y').to_euler()
scene.render.engine='CYCLES'
scene.cycles.samples=5
scene.cycles.max_bounces=3
scene.cycles.use_denoising=True
scene.render.resolution_x=1440
scene.render.resolution_y=960
scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=.4
scene.render.filepath=str(src/'WestWorks.png')
bpy.ops.object.select_all(action='DESELECT')
for screen in bpy.data.screens:
 for area in screen.areas:
  if area.type=='VIEW_3D':area.spaces.active.region_3d.view_perspective='CAMERA'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(src/'WestWorks.blend'))
if '--export-only' not in sys.argv:bpy.ops.render.render(write_still=True)


