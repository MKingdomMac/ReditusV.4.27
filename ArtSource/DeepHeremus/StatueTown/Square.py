"""Build Deep Heremus' square in a clean background Blender 5 process. Units in metres, +Y north."""
import bpy,math,random,json,sys
from pathlib import Path
from math import sin,cos,radians,pi,tau
from mathutils import Vector as V,Euler
assert bpy.app.background
bpy.ops.wm.read_factory_settings(use_empty=True)
root=Path(__file__).resolve().parent
atlas=json.loads((root/'Tiles.json').read_text())
sand=json.loads((root/'Sand.json').read_text())
sc=bpy.context.scene
rng=random.Random(5412)
rand=rng.uniform
X,Y,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
mat=bpy.data.materials.new('M_DH_StatueSquare')
mat.use_nodes=True
nt=mat.node_tree;link=nt.links.new;bs=nt.nodes.get('Principled BSDF')
def node(t,x,y):
 o=nt.nodes.new('ShaderNode'+t);o.location=(x,y);return o
def tex(s,y):
 o=node('TexImage',-1050,y)
 o.image=bpy.data.images.load(str(root/('T_DH_StatueSquare'+s+'.png')));o.interpolation='Closest'
 if s:o.image.colorspace_settings.name='Non-Color'
 return o.outputs[0]
link(tex('',400),bs.inputs['Base Color'])
mix=node('SeparateColor',-590,0);link(tex('_ORM',0),mix.inputs[0])
link(mix.outputs[1],bs.inputs['Roughness']);link(mix.outputs[2],bs.inputs['Metallic'])
flip=node('VectorMath',-700,-380);flip.operation='MULTIPLY_ADD';flip.inputs[1].default_value=(1,-1,1);flip.inputs[2].default_value=(0,1,0)
link(tex('_N',-400),flip.inputs[0]);nn=node('NormalMap',-440,-340);link(flip.outputs[0],nn.inputs['Color']);link(nn.outputs[0],bs.inputs['Normal'])
def ground(x,y):
 u=max(0,min(139.99,(x-10000)/40));v=max(0,min(99.99,(y+12200)/40));i,j=int(u),int(v)
 def row(k):return (1-u+i)*sand[k][i]+(u-i)*sand[k][i+1]
 return ((1-v+j)*row(j)+(v-j)*row(j+1))*.01
data={};models={}
output=root
# An optional exporter can consume just-completed sections and clear the buffers.
# The standalone build keeps the same geometry in one mesh per landmark.
def part(*args):
 pass
def start():
 global verts,faces,uv,hulls
 verts=[];faces=[];uv=[];hulls=[]
def poly(points,t,uvs=None):
 if not uvs and len(points)==4 and t in ('stone','brick','pave','redpave','ivory','plaster'):
  # Keep little steps and stone courses at the same texel density as the wall.
  # The old full-atlas mapping could squeeze a whole wall onto a thin ledge.
  width=((V(points[1])-V(points[0])).length+(V(points[2])-V(points[3])).length)/2
  size=((V(points[2])-V(points[1])).length+(V(points[3])-V(points[0])).length)/2
  density=54 if t in ('pave','redpave') else 64
  uw=min(1,width*density/atlas[t][2]);vh=min(1,size*density/atlas[t][3])
  u0=(1-uw)*.327;v0=(1-vh)*.424
  uvs=[(u0,v0+vh),(u0+uw,v0+vh),(u0+uw,v0),(u0,v0)]
 if not uvs:uvs=[(0,1),(1,1),(1,0),(0,0)][:len(points)]
 assert len(uvs)==len(points)
 x,y,w,h=atlas[t]
 faces.append(tuple(range(len(verts),len(verts)+len(points))))
 verts.extend([tuple(q)for q in points]);uv.extend([((x+.52+(w-1.04)*u)/1024,1-(y+.52+(h-1.04)*v)/512)for u,v in uvs])
def sides(p,A,B,C,t,front=None,side=None,top=None):
 p=V(p)
 for n,u,v,tx in [(-B,A,C,front or t),(B,-A,C,t),(A,B,C,side or t),(-A,-B,C,side or t),(C,A,B,top or t),(-C,-A,B,t)]:
  a=p+n;poly((a-u-v,a+u-v,a+u+v,a-u+v),tx)
def box(x,y,z,w,d,h,t='beam',f=None,s=None,top=None,ang=(0,0,0)):
 M=Euler(tuple(radians(a)for a in ang)).to_matrix()
 sides((x,y,z),M@X*w/2,M@Y*d/2,M@Z*h/2,t,f,s,top)
def beam(a,b,w,t='oak',d=None):
 a,b=V(a),V(b);D=(b-a)/2
 B=D.normalized().cross(Y if abs(D.normalized().y)<.94 else X).normalized()
 C=D.normalized().cross(B).normalized()
 sides((a+b)/2,D,B*w/2,C*(d or w)/2,t)
def drum(x,y,z,r,l,t='copper',cap=None,axis=2,N=12,r2=None):
 a,b,c=[(Y,Z,X),(X,Z,-Y),(X,Y,Z)][axis];p=V((x,y,z));r2=r if r2==None else r2
 def pt(i,j):return p+c*l*(j-.5)+(a*cos(tau*i/N)+b*sin(tau*i/N))*(r2 if j else r)
 for i in range(N):
  lo=i/N;hi=(i+1)/N
  poly([pt(i,0),pt(i+1,0),pt(i+1,1),pt(i,1)],t,[(lo,1),(hi,1),(hi,0),(lo,0)])
 for j in [0,1]:
  order=list(range(N))[::1 if j else -1]
  poly([pt(i,j)for i in order],cap or t,[(.5+.497*cos(tau*i/N),.5-.497*sin(tau*i/N))for i in order])
def hull(x,y,z,w,d,h):
 hulls.append(((x,y,z),(w,d,h)))
def finish(tag):
 n='SM_DH_'+tag
 bpy.ops.object.select_all(action='DESELECT')
 m=bpy.data.meshes.new(n);m.from_pydata(verts,[],faces);m.update()
 layer=m.uv_layers.new(name='Pixel')
 for l in m.loops:layer.data[l.index].uv=uv[l.vertex_index]
 o=bpy.data.objects.new(n,m);sc.collection.objects.link(o);m.materials.append(mat)
 o.select_set(True);bpy.context.view_layer.objects.active=o
 bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT')
 bpy.ops.mesh.remove_doubles(threshold=.00001);bpy.ops.mesh.quads_convert_to_tris(quad_method='BEAUTY',ngon_method='BEAUTY')
 bpy.ops.object.mode_set(mode='OBJECT');m.update();assert not m.validate(),n
 group=[o]
 for i,(p,d)in enumerate(hulls):
  bpy.ops.mesh.primitive_cube_add(size=1,location=p)
  obj=bpy.context.object;obj.name='UCX_'+n+'_%02d'%i;obj.hide_render=True;obj.dimensions=d
  bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);group.append(obj)
 bpy.ops.object.select_all(action='DESELECT')
 for g in group:g.select_set(True)
 bpy.context.view_layer.objects.active=o
 bpy.ops.export_scene.fbx(filepath=str(output/(n+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False)
 data[tag]=[len(m.polygons),len(hulls),[round(q,3)for q in o.dimensions]]
 for g in group[1:]:g.parent=o;g.hide_set(True)
 models[tag]=o
 print('TOWN',tag,data[tag])
def rose():
 start()
 box(0,0,-.12,.618,.618,.99,'stone');box(0,0,.387,.59,.59,.13,'iron')
 beam((0,0,.25),(.17,0,2.17),.143,'beam')
 beam((-.144,0,2.046),(1.08,.02,1.94),.094,'oak')
 for x in [.32,.94]:
  box(x,0,1.91,.076,.105,.17,'brass')
 # Curved pennant with the crest on both faces.
 for i in range(8):
  def pt(j,v,k):
   u=j/8
   return V((.279+.737*u+.095*v,.045*sin(u*9+v)+.173*v+k*.011,1.972-.069*u-v*(1.075+.045*sin(11*u)-.079*u)))
  for k in [-1,1]:
   a,b=(i,i+1)if k<0 else(i+1,i)
   poly([pt(a,1,k),pt(b,1,k),pt(b,0,k),pt(a,0,k)],'rose',[(a/8,1),(b/8,1),(b/8,0),(a/8,0)])
  if i in [2,3,6]:poly([pt(i,1,-1),pt(i+1,1,-1),pt(i,1,-1)+V((.05,.01,-.13))],'cloth')
 finish('RoseStandard')
def lorry():
 start()
 # In the West Yard the original faces local -X, wheels sit ~5 cm in sand.
 box(0,0,.49,4.11,1.16,.23,'iron');box(.32,0,.65,3.58,1.38,.13,'beam')
 for s in [-1,1]:
  box(.18,s*.64,.4,3.71,.1,.15,'iron')
  box(-.44,s*.751,.405,.94,.27,.075,'steel')
  box(.29,s*.645,.51,.45,.251,.32,'clockwork')
 for x,r in [(-1.426,.388),(1.49,.438)]:
  z=r-.048
  drum(x,0,z,.094,1.49,'iron',axis=1,N=8)
  for s in [-1,1]:
   y=s*.73
   drum(x,y,z,r,.263,'rubber','rim',1,20)
   drum(x,s*.871,z,r*.248,.059,'copper','iron',1)
   drum(x,s*.91,z,.063,.031,'brass',axis=1,N=8)
   for i in range(9):
    a=.15+i*.317
    def f(alpha):return (x+(r+.075)*cos(alpha),y,z+(r+.075)*sin(alpha))
    if x<0 and s<0 and i==8:continue
    beam(f(a),f(a+.325),.037,'green' if i%5 else 'copper',.365)
 box(-1.45,0,1.012,1.097,.969,.73,'green',f='vent',s='grille')
 box(-1.46,0,1.03,1.079,.985,.66,'vent',s='grille',top='pine')
 box(-1.452,0,1.386,1.106,.968,.095,'pine')
 for s in [-1,1]:
  beam((-2,s*.46,1.35),(-1.004,s*.46,1.395),.067,'brass')
  drum(-1.988,s*.603,1.015,.163,.162,'brass','valve',0)
  drum(-2.081,s*.603,1.015,.124,.034,'lime','lime',0)
  box(-2.13,s*.576,.501,.112,.081,.19,'brass')
 beam((-1.98,0,1.46),(-.97,0,1.46),.031,'brass')
 box(-2.01,0,1.009,.074,.969,.844,'brass',s='grille')
 box(-2.115,0,.51,.151,1.737,.148,'iron')
 drum(-1.97,0,1.481,.071,.106,'brass',N=8)
 box(-.477,0,.956,1.015,1.302,.795,'green',s='pine')
 box(-.07,0,1.67,.107,1.276,.692,'green')
 box(-.43,0,1.35,.788,1.2,.14,'boot')
 box(-.226,0,1.53,.163,1.102,.453,'ruby',ang=(0,8,0))
 drum(-.805,.275,1.539,.154,.035,'boot','valve',0)
 for s in [-1,1]:
  box(-.468,s*.664,.979,.883,.061,.813,'panel',s='iron')
  beam((-.975,s*.628,1.342),(-.811,s*.593,2.006),.071,'green')
  beam((-.051,s*.628,1.342),(-.06,s*.596,2),.076,'green')
  box(-.119,s*.702,1.253,.154,.05,.035,'brass')
  # Shards remaining at the lower edges of the split windshield.
  for j in range(4):
   y=s*(.047+j*.12);z=1.403
   u=rand(.04,.22)
   pts=[(-.961,y,z),(-.961,y+s*.116,z),(-.961+u*.22,y+s*.088,z+u)]
   poly(pts,'glass');poly(pts[::-1],'glass');beam(pts[1],pts[2],.012,'lime')
 beam((-.968,0,1.322),(-.81,0,2),.044,'brass')
 box(-.428,0,2.027,.992,1.484,.13,'green')
 box(-1.027,0,2.033,.39,1.456,.055,'visor',ang=(0,-14,0))
 for s in [-1,0,1]:box(-.437,s*.565,2.1,.886,.036,.026,'brass')
 # Pressure tank and plumbing.
 drum(.508,0,1.168,.489,.898,'copper','iron',0,16)
 for x in [.154,.805]:drum(x,0,1.168,.513,.066,'brass','copper',0,16)
 drum(.642,0,1.86,.126,.577,'iron',N=10)
 for z in [1.719,2.118]:drum(.642,0,z,.166,.064,'brass','coal',N=10)
 drum(.254,0,1.693,.073,.143,'brass',N=8)
 for s in [-1,1]:
  for j in [0,1]:
   x=.574+j*.135
   pts=[(x,s*.55,1.12),(x,s*.55,1.557),(x,s*.472,1.677),(x,s*.32,1.73),(x,s*.247,1.526)]
   for a,b in zip(pts,pts[1:]):beam(a,b,.061,'copper')
   drum(x,s*.55,1.41,.053,.059,'brass',N=8)
  drum(.247,s*.56,1.16,.142,.062,'iron','valve',1)
  for z in [.837,1.024,1.222]:
   length=1.28 if z<1.2 or s>0 else .842
   box(2.201-length/2,s*.726,z,length,.068,.141,'oak'if z<1.2 else 'board')
  for x in [.97,1.582,2.146]:box(x,s*.773,1.01,.065,.071,.722,'iron')
 box(1.567,0,.727,1.31,1.497,.123,'oak')
 for z in [.832,1.03,1.222]:box(2.175,0,z,.083,1.461,.155,'board')
 for x,y,z in [(1.362,-.31,.991),(1.832,.135,1.022),(1.4,-.302,1.375)]:
  box(x,y,z,.456,.496,.403,'crate',ang=(0,0,rand(-14,14)))
 drum(1.257,.354,1.17,.23,.781,'ruby',N=10)
 for z in [.996,1.464]:drum(1.257,.354,z,.243,.048,'iron',N=10)
 hull(0,0,.665,4.28,1.483,1.17);hull(-.11,0,1.599,1.517,1.221,.637)
 finish('SalvageLorry')
if __name__=="__main__":rose();lorry()
def front(x,y,z,w,h,t,d=.089):
 box(x,y,z,w,d,h,'beam',f=t)
def stairs(x,y,w):
 for j in range(3):box(x,y-.136*j,.11-j*.145,w+.15*j,.57,.35,'stone',top='pave')
def barrel(x,y,z,r=.283):
 drum(x,y,z+r*1.4,r,2.8*r,'oak','board',N=10)
 for a in [.38,2.3]:drum(x,y,z+r*a,r*1.03,r*.2,'iron',N=10)
def clutter(x,y,z,w,d,count):
 for j in range(count):
  b=rand(.11,.43)
  box(x+rand(-w,w),y+rand(-d,d),z,b,b*rand(.5,1.5),b*.86,rng.choice(['stone','oak','brick','tile','lime']),ang=(rand(-25,25),rand(-20,20),rand(0,90)))
def window(x,y,z,w,h,i=0,shutter=False):
 front(x,y,z,w,h,'win'+str(i),.122)
 box(x,y-.045,z-h*.48,w+.145,.25,.126,'stone')
 if shutter:
  for s in [-1,1]:
   box(x+s*w*.595,y-.088,z,.175*w,.093,.836*h,'teal',ang=(0,0,s*9))
   for k in [-.23,.23]:box(x+s*w*.6,y-.145,z+h*k,w*.17,.05,.076,'brass')
def awning(x,y,z,w,tx='stripe'):
 box(x,y-.343,z,w,1,.06,tx,ang=(24,0,0))
 box(x,y-.794,z-.275,w,.076,.207,tx)
 for s in [-1,1]:
  q=x+s*w*.45;beam((q,y,z-.78),(q,y-.76,z-.19),.056,'iron')
def sidewindows(w,d,z,h,tx='win1'):
 for s in [-1,1]:
  for j in [-.255,.255]:
   box(s*(w*.5+.012),d*j,z,.1,1.09,h,'teal',s=tx)
   box(s*(w*.5+.042),d*j,z-h*.48,.211,1.233,.113,'stone')
def cornice(w,d,z,t='brick'):
 for dx,dz,g,tx in [(.11,-.115,.202,'beam'),(.21,.036,.138,t),(.31,.127,.075,'lime')]:
  box(0,0,z+dz,w+dx,d+dx,g,tx)
def brokenwall(w,d,z,colors=['brick','ivory']):
 for j in range(4):
  W=(w,d)[j%2];s=(-1,1)[j>1]
  for i in range(int(W/.366)):
   a=-W*.5+.2+i*.366;h=rand(.126,.31)+(0 if -W*.2<a<W*.23 else .31)
   if rng.random()<.17:continue
   x,y,b,c=(a,s*d*.46,.37,.301)if j%2==0 else(s*w*.46,a,.301,.37)
   box(x,y,z+h*.5,b,c,h,rng.choice(colors),ang=(0,rand(-5,5),0))
def tavern():
 start();w,d=5.3,4.14
 # Shorter ground floor leaves the east corner passable beneath the gable.
 box(-.65,0,-.417,4,d,1.39,'stone')
 box(-.65,0,1.455,4,d,2.39,'plaster')
 hull(-.65,0,1.027,4,d,3.33)
 for x in [-2.6,-.96, .39,1.295]:
  box(x,-2.09,1.425,.13,.165,2.7,'beam')
 front(-.29,-2.129,1.378,1.13,2.205,'door')
 stairs(-.29,-2.24,1.3)
 window(-1.784,-2.09,1.68,1.27,1.65,1)
 window(.872,-2.098,1.666,.852,1.57)
 for s in [-1,1]:box(-2.66,s*1.002,1.414,.12,1.41,1.735,'oak',s='win1')
 for y in [-1.861,1.91]:
  beam((1.06,y,1.81),(2.34,y,2.82),.155,'oak')
  box(1.608,y,2.68,2.24,.26,.287,'beam')
 box(0,0,2.778,w+.24,d+.385,.25,'oak')
 part('Base_Inn',0)
 box(.0,0,4.02,w,d,2.359,'ivory')
 hull(0,0,4,w,d,2.42)
 for x in [-2.612,-1.24,0,1.24,2.612]:
  box(x,-2.115,4,.138,.136,2.47,'beam')
 for s in [-1,1]:
  for x,tx in [(.632,0),(1.946,2)]:window(s*x,-2.108,4.081,1.037,1.61,tx)
  for y in [-1.99,0,1.983]:
   box(s*2.639,y,4.033,.13,.154,2.51,'beam')
  for yy in [-1,1]:
   box(s*2.671,yy,4,.102,1.052,1.4,'teal',s='win0')
 part('Floor_HalfTimber',2.778)
 # Collapsed pitched roof with split shingle courses and an exposed timber lattice.
 for y in [-2.08,2.08]:
  pts=[(-2.64,y,5.18),(2.64,y,5.18),(0,y,7.145)]
  if y>0:pts.reverse()
  poly(pts,'plaster',[(0,1),(1,1),(.5,0)])
  for i in [-2,-1,0,1,2]:
   x=i*.751;h=1.982-abs(x)*.73;box(x,y*1.023,5.17+h/2,.146,.159,h,'beam')
 box(0,0,5.163,5.67,4.465,.198,'beam',top='coal')
 for s in [-1,1]:
  beam((0,-2.202,5.294),(s*1.758,-2.202,5.848),.105,'beam')
  for j in range(8):
   y=-2.354+j*.667
   beam((0,y,7.205),(s*2.94,y,5.128),.112,'oak')
  for j in range(5):
   x=(j+.5)*.59;z=7.285-.708*x
   for i in range(4):
    if (s>0 and (i,j) in [(0,2),(1,2),(1,1),(1,3),(2,2),(2,1),(2,0),(3,1)])or(s<0 and(i,j)in [(2,2),(3,2),(2,3),(1,4)]):continue
    box(s*x,-1.782+i*1.184,z,.806,1.221,.105,'beam',top=rng.choice(['tile','tile2','tile']),ang=(0,s*35+rand(-4,4),0))
  beam((0,-2.412,7.231),(s*3.01,-2.412,5.109),.213,'beam')
  for j in [0,1,2]:
   x=.749*j+.46
   beam((s*x,-2.29,7.23-.708*x),(s*x,2.314,7.23-.708*x),.07,'beam')
 for yy in [-1.385,1.845]:box(0,yy,7.348,.204,1.075,.16,'tile')
 front(0,-2.292,5.84,.868,.878,'briar')
 box(-1.93,.94,6.386,.575,.626,2.496,'stone')
 box(-1.93,.94,7.635,.707,.761,.202,'brick',top='coal')
 part('Roof_BrokenGable',5.163)
 front(-.405,-2.381,2.947,4.63,1.064,'sign',.213)
 beam((-2.42,-2.157,3.941),(-3.32,-2.197,3.941),.083,'brass')
 front(-3.04,-2.237,3.272,.721,.99,'mug',.103)
 for x in [-3.25,-2.85]:beam((x,-2.22,3.971),(x,-2.22,3.651),.034,'iron')
 part('Trim_Inn',0)
 awning(-1.731,-2.18,2.39,1.68,'cloth')
 for x in [-2.36,-1.72]:barrel(x,-2.55,.01)
 box(-2.595,-2.99,.272,.528,.484,.591,'crate',ang=(0,0,-18))
 clutter(1.222,-2.26,.008,.27,.405,9)
 part('Dress_Inn',0)
 if verts:finish('LanternTavern')
def terrace_set(x,y,z,shade):
 drum(x,y,z+.723,.466,.088,'board','oak')
 drum(x,y,z+.368,.073,.735,'iron',N=8);drum(x,y,z+.044,.269,.088,'iron',N=8)
 for a in [0,2.08,4.19]:
  ca=cos(a);sa=sin(a);xx=x+ca*.748;yy=y+sa*.748
  drum(xx,yy,z+.433,.225,.074,'teal',N=8)
  for s in [-1,1]:
   for v in [-1,1]:
    q=xx+ca*.146*s+sa*.122*v;r=yy+sa*.146*s-ca*.122*v
    box(q,r,z+.225,.045,.045,.45,'iron')
    if s>0:box(q,r,z+.69,.045,.045,.507,'iron')
  box(xx+ca*.166,yy+sa*.166,z+.876,.064,.41,.18,'teal',ang=(0,0,math.degrees(a)))
 if shade:
  drum(x,y,z+1.61,.031,1.81,'brass',N=6)
  for i in range(12):
   def edge(j):return V((x+1.098*cos(j*tau/12),y+1.098*sin(j*tau/12),z+2.066))
   t='cloth'if i%2 else 'lime'
   p=edge(i);q=edge(i+1)
   poly((p,q,(x,y,z+2.473)),t,[(0,1),(1,1),(.5,0)])
   poly((p-Z*.106,q-Z*.106,q,p),t)
  drum(x,y,z+2.489,.062,.113,'brass',N=8)
 else:
  drum(x+.132,y,z+.841,.063,.157,'lime',N=8)
def cafe():
 start();w=6.04;d=4.58
 box(0,0,-.666,w,d,1.719,'stone');box(0,0,.518,w,d,.692,'teal')
 box(0,0,1.921,w,d,2.294,'plaster')
 hull(0,0,.819,w,d,4.257)
 cornice(w,d,3.113,'lime')
 for s in [-1,1]:
  box(2.89*s,-2.298,1.711,.207,.17,2.836,'brick')
  for x in [1.206,2.188]:window(s*x,-2.31,1.781,.96,1.886,1)
 front(0,-2.383,1.489,1.309,2.482,'door')
 stairs(0,-2.47,1.46);sidewindows(w,d,1.743,1.975)
 part('Base_Cafe',0)
 awning(0,-2.35,3.013,5.561)
 part('Trim_Stripes',0)
 for yy in [-2.205,2.205]:
  for j in range(17):
   x=-2.886+j*.36
   box(x,yy,3.714,.035,.039,.841,'iron')
  for z in [3.378,3.993,4.126]:box(0,yy,z,5.93,.076,.066,'iron')
 for xx in [-2.93,2.93]:
  for j in range(13):box(xx,-2.175+j*.36,3.705,.041,.038,.847,'iron')
  for z in [3.379,4.126]:box(xx,0,z,.081,4.465,.081,'iron')
 part('Roof_Terrace',3.277)
 box(0,-2.283,3.696,1.88,.326,1.256,'ivory',f='briar')
 box(0,-2.281,4.342,2,.411,.128,'brass')
 front(0,-2.289,5.197,1.308,1.625,'roseSign',.186)
 part('Trim_RoseCrest',3.277)
 terrace_set(-1.539,.647,3.285,True);terrace_set(1.533,.939,3.285,True)
 terrace_set(.193,-.904,3.285,False)
 part('Trim_Bistro',3.277)
 box(-2.219,-2.605,.39,.655,.612,.699,'crate')
 barrel(2.456,-2.686,.091)
 for s in [-1,1]:
  drum(2.896*s,-2.455,1.84,.063,3.219,'copper',N=8)
  for z in [.893,2.633]:drum(s*2.896,-2.455,z,.094,.08,'brass',N=8)
 part('Dress_Cafe',0)
 if verts:finish('TerraceCafe')
if __name__=="__main__":tavern();cafe()
def tower():
 start()
 box(0,0,-.457,3.31,3.4,1.46,'stone')
 box(0,0,2.442,3.28,3.38,4.53,'plaster')
 front(0,-1.74,1.426,1.43,2.392,'door')
 front(0,-1.728,3.492,1.017,1.39,'briar')
 stairs(0,-1.81,1.673)
 sidewindows(3.28,3.38,2.517,2.52)
 for s in [-1,1]:
  for t in [-1,1]:
   box(s*1.497,t*1.55,2.425,.343,.351,4.667,'brick')
   box(s*1.495,t*1.544,4.336,.461,.469,.316,'lime')
 cornice(3.33,3.41,4.761,'brass')
 part('Clock_Foundation',0)
 box(0,0,6.64,2.961,2.961,3.607,'ivory')
 for s in [-1,1]:
  for t in [-1,1]:box(s*1.384,t*1.384,6.7,.245,.245,3.676,'stone')
  drum(0,s*1.505,6.85,1.206,.238,'brass','dial',1,24)
  drum(s*1.505,0,6.85,1.206,.238,'brass','dial',0,24)
 cornice(3,3,8.463,'brass')
 part('Clock_Dials',4.89)
 for i,(z,r,R,H) in enumerate([(8.756,1.51,1.46,.29),(9.096,1.46,1.271,.39),(9.462,1.271,.96,.341),(9.765,.96,.577,.265),(9.981,.577,.206,.186)]):
  drum(0,0,z,r,H,'teal',N=16,r2=R)
  for j in range(8):
   a=j*pi/4
   beam((r*cos(a),r*sin(a),z-H/2),(R*cos(a),R*sin(a),z+H/2),.078,'brass')
 drum(0,0,10.34,.084,.761,'brass',N=8);drum(0,0,10.682,.218,.19,'brass',N=8)
 hull(0,0,3.642,3.3,3.42,9.38)
 part('Clock_Dome',8.628)
 if verts:finish('ClockHouse')
def arcade():
 start()
 xs=(-4.425,-1.475,1.475,4.425)
 for x in xs:
  box(x,0,-.154,.622,.814,1.425,'stone')
  box(x,0,.641,.673,.872,.165,'brick')
  box(x,0,.756,.587,.785,.065,'oak')
  box(x,0,1.505,.455,.637,1.445,'stone')
  box(x,0,2.255,.546,.733,.098,'oak')
  box(x,0,2.359,.658,.817,.114,'brick')
  box(x,0,2.459,.731,.895,.088,'stone')
  hull(x,0,1.101,.523,.714,4.11)
 part('Arcade_Columns',0)
 # Radial voussoirs have common endpoints. The solid recessed spandrels
 # stop at their outer radius. No overlapping box faces or holes at the crown.
 def block(points,r,t,custom=None):
  fore=[(x,-r,z)for x,z in points];rear=[(x,r,z)for x,z in points]
  poly(fore,t,custom);poly(rear[::-1],t,custom[::-1] if custom else None)
  for j in range(4):
   k=(j+1)%4
   poly([fore[j],rear[j],rear[k],fore[k]],t)
 for x in [-2.95,0,2.95]:
  def arch(j,r):
   a=j*pi/13
   return x+cos(a)*r,2.5+sin(a)*r
  for j in range(13):
   a,b=arch(j,1.475),arch(j+1,1.475)
   # Fill tile UVs follow the same masonry courses along the entire bay.
   span=[b,a,(a[0],4.148),(b[0],4.148)]
   block(span,.314,'plaster',[(.018+.964*(xx-x+1.475)/2.95,.055+(4.148-zz)*.506)for xx,zz in span])
   ri=1.139 if j!=6 else 1.051
   block([arch(j,ri),a,b,arch(j+1,ri)],.401 if j==6 else .354+.008*(j%2),'brick' if j in (0,6,12) else 'stone')
  box(x,0,4.205,2.95,.731,.114,'beam')
  box(x,0,4.31,2.95,.837,.096,'brick')
  box(x,0,4.409,2.95,.922,.102,'stone')
 for s in [-1,1]:
  box(s*4.596,0,3.323,.342,.622,1.646,'brick')
  box(s*4.596,0,4.297,.342,.882,.303,'stone')
 part('Arcade_Arches',2.5)
 for x in [-1.475,1.475]:
  front(x,-.477,3.609,.844,1.215,'rose',.098)
  box(x,-.486,4.236,.958,.158,.068,'molding')
  box(x,-.489,2.987,.888,.126,.046,'brass')
 part('Arcade_Roses',2.5)
 if verts:finish('RoseArcade')

def pump():
 start()
 for x in [-.843,.843]:
  for y in [-.843,.843]:box(x,y,1.711,.145,.145,5.227,'iron')
  beam((x,-.826,.16),(x,.825,3.957),.117,'oak');beam((x,.826,.16),(x,-.825,3.957),.117,'oak')
  beam((-.84,x,.12),(.84,x,3.966),.123,'beam')
  beam((.84,x,.12),(-.84,x,3.966),.123,'beam')
 box(0,0,4.175,2.656,2.655,.205,'iron')
 part('Tank_Frame',0)
 drum(0,0,5.615,1.245,2.625,'sheet','iron',N=16)
 for z in [4.404,5.587,6.817]:drum(0,0,z,1.278,.122,'copper',N=16)
 drum(0,0,7.185,1.423,.584,'copper',N=16,r2=.124)
 drum(0,0,7.515,.13,.537,'iron')
 part('Tank_Cistern',4.2775)
 drum(.915,-1.08,2.862,.087,5.941,'copper',N=8)
 for x in [-.41,.06]:box(x,-1.32,2.733,.042,.06,5.741,'iron')
 for i in range(18):box(-.17,-1.32,.164+i*.315,.575,.052,.048,'brass')
 hull(0,0,1.913,1.859,1.859,5.379)
 part('Tank_Ladder',0)
 if verts:finish('WaterTank')
def workshop():
 start()
 w=5.426;d=4.722
 box(0,0,-.57,w,d,1.287,'stone')
 box(0,2.179,1.793,w,.316,3.617,'brick')
 for s in [-1,1]:
  x=s*2.571
  box(x,0,1.767,.284,d,3.616,'plaster')
  box(x,-2.312,1.591,.345,.397,3.349,'beam')
  for j in [-1,1]:box(s*2.714,j*1.028,1.696,.09,1.557,2.098,'teal',s='win1')
 part('Base_Garage',0)
 for s in [-1,1]:
  x=s*2.571
  for y in [-2.516,-1.292,0,1.219,2.42]:
   beam((x*1.117,y,3.326),(0,y,4.417),.169,'oak')
  for j in range(4):
   if j==2 and s==1:continue
   box(x*.555,-1.914+j*1.293,3.916,3.213,1.332,.147,'iron',top='sheet',ang=(0,s*20.4,0))
 beam((-2.88,-2.503,3.314),(2.88,-2.503,3.314),.212,'beam')
 part('Roof_Corrugated',3.48)
 front(0,-2.548,3.653,1.172,1.159,'valve')
 part('Trim_Wheel',3.48)
 for i in range(3):barrel(1.869,.404+i*.633,.08)
 for x in [-1.679,-.966]:box(x,1.633,.413,.696,.655,.655,'crate')
 # Workshop is dressing with a partially shuttered bay and wrecked car.
 for j in range(4):box(.0,-2.21,3.124-j*.188,4.78,.149,.19,'teal')
 hull(0,0,1.28,5.481,4.724,4.11)
 part('Dress_Garage',0)
 if verts:finish('MotorWorks')
def residence(tag,w,d,floors,k):
 start()
 H=2.677*floors
 box(0,0,-1.117,w,d,2.634,'stone')
 box(0,0,.456,w+.073,d+.089,.599,'brick')
 for i in range(floors):
  z=.705+i*2.677
  box(0,0,z+1.139,w,d,2.314,'ivory' if(k+i)%3==0 else 'plaster')
  cornice(w,d,z+2.312,'brick' if k%2 else 'teal')
  count=int(w/1.492)
  for j in range(count):
   x=(j-(count-1)/2)*w/count
   if not i and j==k%count:
    front(x,-d/2-.041,1.467,1.209,2.361,'door')
    stairs(x,-d/2-.109,1.377)
    if k==1:awning(x,-d/2,2.81,1.818,'tile')
   else:
    window(x,-d/2-.046,z+1.025,1.14,1.683,2 if j==0 and i==1 else (k+i)%2,True)
  for s in [-1,1]:
   box(s*(w/2-.089),-d/2,z+1.109,.186,.199,2.389,'brick')
  sidewindows(w,d,z+1.078,1.617)
 if floors>1:
  zz=3.288
  box(.214,-d/2-.282,zz,w*.673,.963,.138,'oak')
  for j in range(12):box(.215+(j-5.5)*w*.057,-d/2-.722,zz+.37,.049,.047,.774,'iron')
  box(.215,-d/2-.722,zz+.76,w*.677,.075,.078,'brass')
 brokenwall(w,d,H+.558)
 box(.0,.0,H+.543,w*.88,d*.871,.064,'coal')
 for i in range(5):
  box(rand(-w*.35,w*.35),0,H+.639,.195,rand(1.675,d),.174,'beam',ang=(rand(-14,13),0,rand(-23,19)))
 clutter(0,0,H+.612,w*.38,d*.37,27)
 for x in [w*.411,w*.327] if k==2 else [-w*.374]:
  drum(x,d*.35,H+.804,.136,rand(1.52,2.45),'copper','coal',N=8)
 if k==2:
  front(0,-d/2-.121,3.025,1.689,1.083,'briar')
  box(w*.414,-d*.547,1.887,.169,.153,3.707,'copper')
  for j in range(3):box(w*.414,-d*.547,1.214+j*.723,.205,.194,.08,'brass')
 if k==3:awning(0,-d/2-.044,2.78,w*.771,'teal')
 if k==4:
  for j in range(2):barrel(w*.25+j*.604,-d/2-.339,.12)
 hull(0,0,H*.5-.664,w,d,H+2.46)
 finish(tag)
def market():
 start()
 for s in [-1,1]:
  for t in [-1,1]:
   box(s*1.604,t*.849,1.184,.071,.082,2.665,'oak')
   drum(s*1.604,t*.849,2.516,.093,.133,'brass',N=6)
  beam((s*1.604,-.854,2.424),(s*1.604,.854,2.424),.081,'oak')
 part('Market_Posts',0)
 for j in range(10):
  def point(i,v):
   u=i/10
   return V((-1.738+3.476*u,v,2.473-.374*sin(u*pi)+.13*(v+.95)))
  p,q=point(j,-.983),point(j+1,-.983)
  poly([p,q,point(j+1,.961),point(j,.961)],'cloth' if j%5 else 'ruby')
  poly([p-Z*.221,q-Z*.221,q,p],'cloth')
  beam(p-Z*.201,q-Z*.201,.028,'brass')
 part('Market_Canopy',2.47)
 box(0,-.461,.451,2.973,.804,.933,'oak',f='stripe',top='board')
 for i in range(5):
  box(i*.527-1.05,-.462,1.025,.476,.511,.209,'crate')
  for j in range(6):
   drum(i*.527-1.19+.148*(j%3),-.563+.143*(j//3),1.153,.083,rand(.11,.217),['green','ruby','lime','brass','cloth'][i],N=6)
 for j in range(2):box(1.21,.429,.293+j*.586,.561,.589,.586,'crate')
 barrel(-1.309,.443,.03)
 hull(0,0,.421,3.287,1.796,1.228)
 part('Market_Fruit',0)
 if verts:finish('MarketStand')
if __name__=="__main__":tower();arcade();pump();workshop();market()
if __name__=='__main__':
 residence('CopperExchange',5.5,4.12,2,2)
 residence('ShutterHouse',4.747,4.301,2,1)
 residence('Apothecary',4.934,3.441,1,3)
 residence('CanalHouse',5.271,4.199,3,4)
# The plaza surface is draped over the existing landscape. All paths are visual only.
def square():
 start()
 def xyz(x,y,drop=0):
  return V((x,y,ground(13359+x*100,-10172-y*100)-6.09+.043+drop))
 def radial(r,t):
  return V((r*cos(t),r*sin(t),0))
 def slab(p,tex):
  poly([xyz(v.x,v.y)for v in p],tex)
 def local(p,t):
  return V((p.x*cos(t)-p.y*sin(t),p.x*sin(t)+p.y*cos(t),0))
 rings=[.94,1.395,1.588,1.735,2.26,2.857,3.408,3.982,4.533,5.067,5.534,5.717,5.976,6.184]
 for j,(r,R) in enumerate(zip(rings,rings[1:])):
  for i in range(64):
   a=i*tau/64;b=a+tau/64
   if j>7 and (rng.random()<.089 or j>=10 and 41<=i<=44):continue
   tex='pave'
   if j in [1,11]or i%8 in [7,0]and j>3:tex='redpave'
   elif j in [2,10,12]or i%8 in [6,1]and j>4:tex='lime'
   elif j<2:tex='teal'
   elif rng.random()<.19:tex='stone'
   slab([radial(r,a),radial(R,a),radial(R,b),radial(r,b)],tex)
 # Streets with intermittent missing stretches and a line of faded red inlaid blocks.
 for i,L in enumerate([12.55,17.95,10.07,18.3,17.6,12.25,9.774,13.4]):
  a=pi*i/4;D=.575
  for k in range(int((L-6.14)/D)):
   for j in range(6):
    if rng.random()<.038+.136*(k*D/(L-6.14))**2:continue
    def p(k,j):
     y=(j-3)*.536
     x=6.214+k*D if k else math.sqrt(6.214**2-y*y)
     return local(V((x,y,0)),a)
    slab([p(k,j),p(k+1,j),p(k+1,j+1),p(k,j+1)],'redpave'if j in [0,5]and k%6!=0 else 'stone' if j in [0,5]else 'pave')
 finish('FabriciusSquare')
def lantern():
 start()
 box(0,0,.021,.305,.305,.653,'stone')
 drum(0,0,1.37,.053,2.195,'iron',N=8)
 for z in [.385,.642,2.388]:drum(0,0,z,.093,.111,'brass',N=8)
 beam((0,0,2.385),(0,-.292,2.657),.063,'iron')
 beam((0,-.292,2.657),(0,-.51,2.621),.063,'iron')
 drum(0,-.51,2.507,.269,.257,'teal','brass',N=10,r2=.05)
 drum(0,-.51,2.275,.101,.216,'lime',N=8,r2=.169)
 drum(0,-.51,2.151,.121,.051,'iron',N=8)
 finish('ArcLamp')
if __name__=='__main__':
 square();lantern()
 (root/'Meshes.json').write_text(json.dumps(data,indent=1))
if __name__=='__main__' and '--proof' in sys.argv:
 for i,(k,o) in enumerate(models.items()):
  o.location=((i%4)*10,(i//4)*10,0)
 bpy.ops.object.select_all(action='DESELECT')
 sc.world=bpy.data.worlds.new("Afternoon")
 sc.world.color=(.65,.52,.44)
 bpy.ops.object.light_add(type='SUN');sun=bpy.context.object;sun.data.energy=2.35;sun.data.angle=.15
 sun.rotation_euler=V((.52,.54,-1.08)).to_track_quat('-Z','Y').to_euler()
 cam=bpy.data.cameras.new('Inspection');c=bpy.data.objects.new('Inspection',cam);sc.collection.objects.link(c);sc.camera=c
 cam.type='ORTHO'
 sc.render.engine='CYCLES';sc.cycles.samples=3;sc.cycles.max_bounces=1;sc.cycles.use_denoising=True
 sc.render.resolution_x=920;sc.render.resolution_y=650;sc.render.resolution_percentage=100
 sc.view_settings.view_transform='Standard'
 sc.render.film_transparent=False
 bpy.context.preferences.filepaths.save_version=0
 for im in bpy.data.images:
  if im.source=='FILE' and im.filepath:im.filepath='//'+Path(im.filepath).name
 for k,o in models.items():
  if k=='FabriciusSquare':o.location=(54,20,0)
 bpy.ops.wm.save_as_mainfile(filepath=str(root/'Square.blend'),compress=True)
 if '--stills' not in sys.argv:sys.exit(0)
 for nm,dx,dy,dz,h,span in [('SalvageLorry',-6,-9,4,1.02,5.64),('LanternTavern',5,-10,5,3.37,11.94),('TerraceCafe',-5,-10,6,2.58,10.672)]:
  for k,o in models.items():o.hide_render=k!=nm
  cam.ortho_scale=span
  point=models[nm].location+V((0,0,h));c.location=point+V((dx,dy,dz))
  c.rotation_euler=(point-c.location).to_track_quat('-Z','Y').to_euler()
  sc.render.filepath=str(root/(nm+'.png'))
  bpy.ops.render.render(write_still=True)

