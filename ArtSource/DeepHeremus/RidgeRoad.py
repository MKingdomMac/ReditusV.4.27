"""Ridge above Deep Heremus. Run in Blender 5 in background. One centimetre per engine unit."""
import bpy,numpy as np,math,random,struct,zlib
from pathlib import Path
out=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
rng=np.random.default_rng(736)
random.seed(309)
# X,Y,Z,half-width. The last two ramps tuck BELOW the existing terrain.
knots=np.array([
 (10650,-27140,1060,402),(9980,-27140,1130,418),(8840,-27140,1210,462),
 (7450,-27140,1330,455),(6500,-28000,1410,441),(6040,-30000,1530,477),
 (6080,-32100,1700,520),(5060,-33900,1800,690),(3030,-34650,1860,760),
 (850,-36400,1930,550),(-1200,-37200,1990,487),(-3110,-37200,2050,494),
 (-5560,-36500,2220,800),(-6740,-35300,2260,812),(-7280,-33000,2390,619),
 (-9630,-31830,2550,543),(-10940,-29930,2780,480),(-10930,-27500,2840,545),
 (-10760,-25200,2700,510),(-10820,-23550,1820,465),(-11010,-22100,1050,469),(-11010,-21550,730,459)],float)
def route(k):
 for _ in range(2):
  k=np.vstack([k[0],np.stack((.75*k[:-1]+.25*k[1:],.25*k[:-1]+.75*k[1:]),axis=1).reshape(-1,4),k[-1]])
 d=np.r_[0,np.cumsum(np.linalg.norm(np.diff(k[:,:2],axis=0),axis=1))]
 s=np.linspace(0,d[-1],int(d[-1]/131)+1)
 return s,np.stack([np.interp(s,d,a)for a in k.T],axis=1)
s,p=route(knots)
t=np.gradient(p[:,:2],axis=0);t/=np.linalg.norm(t,axis=1)[:,None]
normal=np.stack((t[:,1],-t[:,0]),axis=1)
def pos(i,u=0,h=0,v=0):
 x,y=p[i,:2]+normal[i]*u+t[i]*v
 return (x,-(y+30000),p[i,2]-1000+h)
with (out/'RidgeRoad.csv').open('w')as f:
 for (x,y,z,b),(a,c) in zip(p,normal):f.write(f'{x:.2f},{y:.2f},{z:.2f},{b:.2f},{a:.5f},{c:.5f}\n')
# Four horizontal lanes in the atlas. Deliberately broad value groups at game zoom.
N=1024
j,i=np.indices((N,256))
def noise(w,h):return np.repeat(np.repeat(rng.uniform(-1,1,(N//h,256//w)),h,0),w,1)
def pal(c,n):
 colors=np.array([tuple(bytes.fromhex(v))for v in c.split()],np.uint8)
 return colors[np.clip(np.floor(n).astype(int),0,len(colors)-1)]
dirt="361f27 50282c 6d3731 864531 9e5736 b5693d c47e49 d3955a eeb971"
stone="2a1e2b 432836 583340 774335 91533a a86644 c28454 d69c61 efbb77"
metal="171624 272234 423040 69423b 885437 b37042 c09055 e8ba76 ffe0a1"
basalt="211b2a 332836 493644 594349 71524a 896555 a28163 b69b78 dcbc8c"
m=noise(16,32)*.73+noise(8,8)*.5+noise(2,4)*.46+noise(1,1)*.3
r=i-128+6*np.sin(j/43)+3*noise(4,16)
a=3.5+m+1.48*(abs(r)<54+6*m)+.64*(abs(r)<25)+.5*np.sin(j*.147+m*.74)-1.1*(abs(r)>100)
for x in [-34,34]:a-=.95*(abs(r-x)<2)*(m>-.65)
sand=pal(dirt,a)
for _ in range(1790):
 x,y=rng.integers(3,251),rng.integers(3,1018)
 if abs(x-128)<42 and random.random()<.72:continue
 k=random.choice([1,1,2,2,3,5]);sand[y:y+2,x:x+k]=(93,49,42);sand[y,x:x+k-1]=(204,134,75)
def blocks(w,h,color):
 y=(j+np.floor(noise(16,16)*1.8)).astype(int) if h>=24 else j
 x=i+w//2*(y//h%2)
 bx=x%w;by=y%h
 q=(np.sin(np.floor(x/w)*437.53+np.floor(y/h)*119.87)+1)*.78
 code=3.7+q+m-1.1*(by>h*.62)-.93*(bx<2)+1.46*(by<3)-1.16*(bx>w-4)-1.3*(by>=h-2)+.82*(bx==3)
 code[(by==0)|(bx==0)]=.99
 return pal(color,code)
cliff=blocks(32,16,stone)
brick=blocks(16,8,basalt)
iron=pal(metal,2.7+m+1.3*(i%21<4)+2*(i%21==3)-1.6*(j%45<2))
for y in range(6,N-3,14):
 for x in range(5,255,17):iron[y:y+3,x:x+3]=[53,34,33];iron[y,x:x+2]=[239,185,104]
A=np.concatenate([sand,cliff,brick,iron],axis=1)
def chunk(n,b):return struct.pack('>I',len(b))+n+b+struct.pack('>I',zlib.crc32(n+b))
(out/'T_DH_RidgeRoad.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',N,N,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+a.tobytes() for a in A),8))+chunk(b'IEND',b''))
verts=[];faces=[];uv=[]
def quad(coords,tab=0,span=1,v=0,d=.05,off=0):
 n=len(verts);verts.extend(tuple(a*.01 for a in P)for P in coords);faces.append((n+3,n+2,n+1,n))
 u0=(tab+.006+off)*.25;u1=u0+.247*span
 uv.extend(((u0,v),(u1,v),(u1,v+d),(u0,v+d)))
def box(n,across,along,h,w,b,r,k):
 c=np.array(pos(n,across,h,along));l=t[n]*[1,-1];u=normal[n]*[1,-1]
 x=np.r_[u*w/2,0];y=np.r_[l*b/2,0];z=np.array([0,0,r/2])
 for axis,right,back in [(x,y,z),(y,z,x),(z,x,y)]:
  for a in (-1,1):
   c1=c+axis*a;d=right*a;e=back
   quad([c1-d-e,c1+d-e,c1+d+e,c1-d+e],k,min(.98,np.linalg.norm(d)/440),.07,np.linalg.norm(e)/2140)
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
 n=int(np.argmin(abs(s-center)));x=a*(p[n,3]+74)
 for j in range(-3,4):
  h=random.choice([371,592,677,825]) if abs(j)>1 else 863
  y=j*129
  box(n,x,y,h/2-78,152,86,h+178,2)
  box(n,x,y,h+7,174,112,26,3)
  if j<3:
   box(n,x,y+65,64,139,53,189,2)
   if h>406:box(n,x,y+65,422,157,89,48,3)
   if h>701:box(n,x,y+65,794,170,75,80,2)
 for j in (-1,1):
  for k in range(3):
   h=random.randint(233,702);box(n,x+a*(160+171*k),j*399,h/2-117,180,105,h+240,2)
for n in range(17,len(p)-18,22):
 a=random.choice([-1,1]);x=a*(p[n,3]+86)
 box(n,x,0,249,78,78,629,2)
 for h,v in ((210,90),(476,99),(555,118)):box(n,x,0,h,v,v,37,3)
 box(n,x,0,645,53,54,167,3)
m=bpy.data.meshes.new('SM_DH_RidgeRoad');m.from_pydata(verts,[],faces);m.update()
ob=bpy.data.objects.new(m.name,m);bpy.context.collection.objects.link(ob)
layer=m.uv_layers.new(name='Road')
for l in m.loops:layer.data[l.index].uv=uv[l.index]
bpy.context.view_layer.objects.active=ob;ob.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(out/'SM_DH_RidgeRoad.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_tspace=True,add_leaf_bones=False)
print('Road',len(p),'stations',s[-1],'cm',len(faces)*2,'triangles')

