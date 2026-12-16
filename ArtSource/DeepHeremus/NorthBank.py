"""Deep Heremus. Rebuild the local rose basin in Blender 5.2."""
from pathlib import Path
import bpy, numpy as np, math, json, struct,zlib
out=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
z=np.array(json.loads((out/'NorthBank.json').read_text()))
# A buried lip meets the last row of Deep Heremus landscape.
z=np.vstack([z,z[-1]-46])
R,C=z.shape
V=[(i-38,52-j,float(z[j,i])*.01) for j in range(R) for i in range(C)]
F=[]
for j in range(R-1):
    for i in range(C-1):
        a=j*C+i
        F.extend([(a,a+C,a+C+1),(a,a+C+1,a+1)])
m=bpy.data.meshes.new('SM_DH_NorthBank')
m.from_pydata(V,[],F);m.update()
ob=bpy.data.objects.new(m.name,m);bpy.context.collection.objects.link(ob)
uv=m.uv_layers.new(name='Sand')
for l in m.loops:
    j,i=divmod(l.vertex_index,C)
    uv.data[l.index].uv=(i/(C-1),1-j/(R-1))
bpy.context.view_layer.objects.active=ob
ob.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(out/'SM_DH_NorthBank.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_tspace=True,add_leaf_bones=False)
# Paint bands of ochre sand, pale salt along the springs and a warm worn path.
N=2048
rng=np.random.default_rng(8976)
def zoom(a):
    h,w=a.shape
    x=np.linspace(0,w-1,N,dtype='f');y=np.linspace(0,h-1,N,dtype='f')[:,None]
    i=x.astype('i');j=y.astype('i')
    s=x-i;t=y-j
    a=np.pad(a,((0,1),(0,1)),mode='edge')
    return ((1-t)*((1-s)*a[j,i]+s*a[j,i+1])+t*((1-s)*a[j+1,i]+s*a[j+1,i+1])).astype('f')
def noise(k,r=1):
    return zoom(rng.uniform(-1,1,(k,int(r*k))).astype('f'))
x=np.linspace(-3800,5400,N,dtype='f')[None,:]
y=np.linspace(-5200,4300,N,dtype='f')[:,None]
ground=zoom(z)
large=noise(39);vein=noise(93,.63);sand=noise(271,.52);fine=noise(713,.69)
ridge=np.sin(y*.047+large*6+sand*.85+x*.006+vein)
dist=np.abs(x-756+89*np.sin(y*.003)-large*56-vein*23)
path=(dist<(169+np.minimum(100,np.maximum(0,y*.06))))&(y>525)
wet=(ground<115+large*11+fine*2)&(y<1220+large*158)
rim=wet&(ground>100+vein*5)
tile=np.clip(np.floor(4.52+large*1.06+vein*.95+sand*.64+fine*.56+.35*ridge+1.26*path-.61*(dist>890)),0,8).astype('i')
def palette(s):return np.array([list(bytes.fromhex(c)) for c in s.split()],dtype=np.uint8)
sun=palette('3b2330 553032 703a31 86472f 9c5332 ae6238 bc7544 ca8854 e0a768')
blue=palette('191b26 252530 323438 43443f 5c5747 717058 989069 b0a076 dabb84')
grit=palette('301f29 482733 6f3830 8c4936 aa6441 c38551 da9c60 efbd7a ffe0a1')
p=sun[tile]
p[wet]=blue[tile[wet]]
p[rim]=blue[np.minimum(8,tile[rim]+2)]
# Chips are grouped around outcrops, with quiet gaps in the centre lane.
for u,v in rng.integers(14,N-15,(32000,2)):
    if path[v,u] and rng.random()>.18:continue
    if vein[v,u]+large[v,u]<-.32 and rng.random()>.13:continue
    scale=1+(rng.random()>.76)+(rng.random()>.935)
    x0=int(u);y0=int(v)
    col=blue if wet[v,u] else grit
    k=int(rng.integers(2,5))
    for dy,a,b,c in [(1,-2,3,0),(0,-2,3,1),(-1,-1,2,2),(-1,-1,1,3)]:
        p[y0+dy*scale:y0+(dy+1)*scale,x0+a*scale:x0+b*scale]=col[k+(c-1)]
def chunk(k,d):return struct.pack('>I',len(d))+k+d+struct.pack('>I',zlib.crc32(k+d))
b=b''.join(b'\0'+row.tobytes()for row in p)
(out/'T_DH_NorthBank.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',N,N,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b,7))+chunk(b'IEND',b''))

