"""Rebuild Deep Heremus' alternative pass from the original station table. Blender 5."""
import bpy, math, random, sys
import numpy as np
from pathlib import Path
out=Path(__file__).resolve().parent
if not bpy.app.background:
 raise RuntimeError("Run this exporter in a background Blender process")
bpy.ops.wm.read_factory_settings(use_empty=True)
random.seed(309)
road=np.loadtxt(out.parent/'RidgeRoad.csv',delimiter=',')
p=road[:,:4].copy()
p[:,:3] += [-1273,8855,-277]
# Match the dock deck, span the sand and clear the isolated western rock outcrop.
i=np.arange(len(p))
p[:,2]=np.maximum(p[:,2],np.interp(i,[0,10,26,40,55,65,80,105,151,174,188,194,200,210,227,244,264,280,297],
 [1754,1760,1780,1780,1760,1725,1685,1640,1750,2100,2730,2980,2990,2700,2500,2480,2250,1400,300]))
for k in range(3):
 p[1:-1,2]=.25*p[:-2,2]+.5*p[1:-1,2]+.25*p[2:,2]
p[:8,3]=np.linspace(355,p[8,3],8)
s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p[:,:2],axis=0),axis=1))]
np.savetxt(out/'Pass.csv',p,fmt='%.3f',delimiter=',')
normal=road[:,4:]
t=np.c_[-normal[:,1],normal[:,0]]
origin=np.array([-1273,-21145,723])
verts=[];faces=[];uv=[]
def pos(i,u=0,h=0,v=0):
 x,y=p[i,:2]+normal[i]*u+t[i]*v
 return np.array([x,y,p[i,2]+h])
def emit(coords,us,vs):
 # Build in Unreal coordinates. Convert handedness here.
 v=len(verts)
 pts=np.array(coords)
 verts.extend((pts-origin)*[.01,-.01,.01])
 faces.append(tuple(range(v+len(pts)-1,v-1,-1)))
 uv.extend((x,1-y) for x,y in zip(us,vs))
def quad(coords,tab=0,span=1,v=0,d=.05):
 u0=(tab+.006)*.25;u1=u0+.247*span
 emit(coords,[u0,u1,u1,u0],[v,v,v+d,v+d])
def box(n,across,along,h,w,b,r,k):
 c=pos(n,across,h,along)
 x=np.r_[normal[n]*w/2,0];y=np.r_[t[n]*b/2,0];z=np.array([0,0,r/2])
 for axis,right,back in [(x,y,z),(y,z,x),(z,x,y)]:
  for a in (-1,1):
   c1=c+axis*a;d=right*a;e=back
   quad([c1-d-e,c1+d-e,c1+d+e,c1-d+e],k,min(.98,np.linalg.norm(d)/440),.07,np.linalg.norm(e)/2140)
def export(n):
 m=bpy.data.meshes.new(n);m.from_pydata(verts,[],faces);m.update()
 ob=bpy.data.objects.new(n,m);bpy.context.collection.objects.link(ob)
 layer=m.uv_layers.new(name='Road')
 for l in m.loops:layer.data[l.index].uv=uv[l.vertex_index]
 bpy.ops.object.select_all(action='DESELECT')
 bpy.context.view_layer.objects.active=ob;ob.select_set(True)
 bpy.ops.export_scene.fbx(filepath=str(out/(n+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_tspace=True,use_triangles=True,add_leaf_bones=False)
 print(n,len(faces))
 verts.clear();faces.clear();uv.clear()
def bridge(j):return 11500<s[j]<15900 or 27600<s[j]<32100
for n in range(len(p)-1):
 w,b=p[n,3],p[n+1,3];v=s[n]/5100;d=(s[n+1]-s[n])/5100
 # Keep both triangles planar across the playable lane.
 quad([pos(n,-w),pos(n,w),pos(n+1,b),pos(n+1,-b)],0,1,v,d)
 for a in (-1,1):
  # The rock shelves are wider than the causeway to break up its outline.
  def edge(q):
   W=p[q,3]
   h=0 if bridge(q)else 75+35*math.sin(q*.27+2*a)
   g=0 if bridge(q)else 154+45*math.cos(q*.36+a)
   return [pos(q,W*a),pos(q,(W+g*.46+12)*a,h),pos(q,(W+g+21)*a,h-51),pos(q,(W+g+56)*a,-245),pos(q,(W+g*1.54+93)*a,-3200)]
  u=edge(n);z=edge(n+1)
  for j in range(4):
   g=[u[j],u[j+1],z[j+1],z[j]]
   if a<0:g=g[::-1]
   quad(g,2 if bridge(n) else 1,[.12,.12,.26,1][j],v,d)
  if 3<n<len(p)-5:
   x=a*(w-39)
   if n%4==0:
    h=144 if bridge(n)else random.choice([86,92,120,177,197])
    box(n,x,0,h*.45,81,81,h,2);box(n,x,0,h*.95,93,95,19,3)
    if bridge(n):box(n,x,0,30,96,90,17,3)
   if bridge(n):
    box(n,x,62,48,43,143,92,2);box(n,x,62,102,57,142,13,3)
   elif random.random()<.63:box(n,x,60,23,84,145,random.randint(79,148),1)
# Broken brick signal houses. Windows have open gaps and reclaimed bronze lintels.
for center,a in [(8250,-1),(9470,-1),(19270,1),(20200,1),(25900,-1),(27600,1)]:
 # Keep the north bend and west bridge approach clear. Consume the
 # same random heights so the other ruins and posts stay where they were.
 clear_view=center in (19270,20200,27600)
 n=int(np.argmin(abs(s-center)));x=a*(p[n,3]+74)
 for j in range(-3,4):
  h=random.choice([371,592,677,825]) if abs(j)>1 else 863
  if clear_view:continue
  y=j*129
  box(n,x,y,h/2-78,152,86,h+178,2)
  box(n,x,y,h+7,174,112,26,3)
  if j<3:
   box(n,x,y+65,64,139,53,189,2)
   if h>406:box(n,x,y+65,422,157,89,48,3)
   if h>701:box(n,x,y+65,794,170,75,80,2)
 for j in (-1,1):
  for k in range(3):
   h=random.randint(233,702)
   if not clear_view:box(n,x+a*(160+171*k),j*399,h/2-117,180,105,h+240,2)
for n in range(17,len(p)-18,22):
 a=random.choice([-1,1]);x=a*(p[n,3]+86)
 # Keep the entire inside edge free of tall posts, including the turns
 # where the path briefly runs parallel to the gameplay camera.
 if a>0:continue
 box(n,x,0,249,78,78,629,2)
 for h,v in ((210,90),(476,99),(555,118)):box(n,x,0,h,v,v,37,3)
 box(n,x,0,645,53,54,167,3)

# Three missing spans. Wrap the underside and lips around the ragged asphalt.
def span(stations):
 for a,b in zip(stations,stations[1:]):
  x,y,z,w=a;X,Y,Z,W=b
  def at(t,u,h):
   x,y,z,w=t;return np.array([x,y+u,z+h])
  def strip(u,v,U,V,h,l,k):
   parts=[at(a,u,h),at(b,U,h),at(b,V,l),at(a,v,l)]
   if k==0:
    emit(parts,[.0015,.0015,.2485,.2485],[(9377-x)/5100,(9377-X)/5100,(9377-X)/5100,(9377-x)/5100])
   else:quad(parts,k,min(.98,(X-x)/680),.02,.09)
  strip(-w,w,-W,W,0,0,0)
  strip(w,-w,W,-W,-64,-64,2)
  for j in [-1,1]:
   d=j*w;D=j*W
   strip(d,d,D,D,-64*j*(j+1)/2,64*j*(1-j)/2,2)
   if x<10480 and x>=9377 or 11465<=x<11990 or 12960<=x<13480:
    # Low stone coping with a rusty cap, separated from the travel lane.
    u=d-j*32;U=D-j*32
    strip(d,d,D,D,39*(j+1)/2,39*(1-j)/2,2)
    strip(u,u,U,U,39*(1-j)/2,39*(j+1)/2,2)
    strip(min(d,u),max(d,u),min(D,U),max(D,U),39,39,3)
span([(9377,-18285,1754,355),(9650,-18269,1752,316),(9890,-18235,1751,264),(10100,-18208,1754,223),(10310,-18215,1757,211),(10480,-18242,1765,203),(10630,-18252,1768,198)])
span([(11390,-18291,1785,199),(11465,-18296,1786,206),(11732,-18267,1780,229),(11990,-18245,1786,205),(12096,-18250,1785,195)])
span([(12810,-18287,1769,195),(12960,-18294,1768,204),(13240,-18284,1760,231),(13480,-18274,1767,206),(13648,-18273,1769,193)])
# Reuse the diagonals of the shipped deck and parapets, including nonplanar
# corners where changing Blender's triangulation changes collision height.
def preserve_deck():
 bits=np.unpackbits(np.frombuffer(bytes.fromhex((out/'Pass.diagonals').read_text()),np.uint8))
 assert len(faces)==8927 and len(bits)==8928
 tris=[]
 for (a,b,c,d),flip in zip(faces,bits):
  tris.extend(((a,b,d),(b,c,d)) if flip else ((a,b,c),(a,c,d)))
 faces[:]=tris
preserve_deck()
export('SM_DH_Pass')
if '--road-only' in sys.argv:
 sys.exit(0)

# Separate props. Index strips for the painted iron, brass, timber and tire shader.
origin=np.zeros(3)
def panel(c,k):
 emit(c,[k+.015,k+.985,k+.985,k+.015],[.015,.015,.985,.985])
def cub(c,w,d,h,k):
 x,y,z=np.diag([w/2,d/2,h/2])
 for normal_,a,b in [(x,y,z),(y,z,x),(z,x,y)]:
  for side in [-1,1]:
   o=c+side*normal_;v=side*a
   panel([o-v-b,o+v-b,o+v+b,o-v+b],k)
def roll(c,ax,h,r,k,cap=None,n=12):
 c=np.array(c)
 a,b,v=np.roll(np.eye(3),-ax,axis=0)
 rings=[]
 for sign in [-1,1]:
  ring=[c+a*sign*h*.5+r*(b*math.cos(i*math.tau/n)+v*math.sin(i*math.tau/n)) for i in range(n)]
  rings.append(ring)
  f=ring[::sign];d=k if cap==None else cap
  emit(f,[d+.5+np.dot(p-c,b)*.485/r for p in f],[.5+np.dot(p-c,v)*.485/r for p in f])
 for i in range(n):
  panel([rings[0][i-1],rings[0][i],rings[1][i],rings[1][i-1]],k)
def wheels(x,r,y,missing=False):
 for sgn in [-1,1]:
  if missing and sgn==1:
   roll((x,y,31),1,23,14,1,3);continue
  roll((x,sgn*y,r-5),1,23,r,0,6,16)
  roll((x,sgn*(y+12),r-5),1,7,r*.24,1,3)
def headlights(x,y,z):
 for side in [-1,1]:roll((x,side*y,z),0,16,10,3,8)
# Short bonnet, low steam drum and broken rails of a freight bed
cub([0,0,61],416,126,26,1)
cub([-145,0,102],117,100,69,2)
cub([-205,0,101],9,81,62,7)
cub([-212,0,62],18,164,12,1)
headlights(-198,63,99)
cub([-47,0,111],100,131,94,2)
cub([-47,0,186],91,120,60,5)
for a in [-92,-5]:
 for b in [-62,62]:cub([a,b,187],8,8,64,1)
cub([-49,-4,218],116,149,10,2)
cub([-56,0,154],100,135,6,3)
roll([49,0,123],0,94,51,1,1)
for x in [14,77]:roll([x,0,123],0,8,53,3)
roll([59,-7,195],2,61,13,1,0)
roll([59,-7,225],2,10,19,3,0)
cub([160,0,80],130,154,15,4)
for side in [-1,1]:
 for j in range(3):
  length=126 if j<2 or side<0 else 72
  cub([98+length/2,side*74,96+j*18],length,7,16,4)
 for x in [101,212]:cub([x,side*79,113],8,7,78 if x==101 else 55,1)
cub([220,0,103],10,143,44,4)
wheels(-137,42,72);wheels(161,46,72)
export('SM_DH_Lorry')
# Runabout. Tiny brass boiler, missing near wheel, broken cloth top and luggage.
cub([0,0,45],272,104,18,1)
cub([-54,0,74],140,111,48,9)
roll([61,0,82],0,117,43,9,7)
for x in [17,99,118]:roll([x,0,82],0,7,44,3,7)
roll([78,9,136],2,40,9,3);roll([78,9,157],2,9,14,1,0)
headlights(111,46,88)
cub([-65,0,109],24,100,56,1)
cub([-112,1,116],59,95,41,4)
for side in [-1,1]:
 cub([-120,side*26,116],37,6,45,3)
 cub([-63,side*51,142],6,6,97,3)
 cub([2,side*51,149],5,5,79 if side==-1 else 43,1)
cub([-43,-9,191],100,90,6,10)
cub([-74,44,183],40,15,13,10)
wheels(-94,37,59);wheels(87,32,58,True)
roll([118,97,6],2,16,32,0,6,16)
export('SM_DH_Roadster')

