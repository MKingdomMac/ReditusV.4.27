"""Original Rediit overlook kit. Coordinates in cm, +Y north in Blender."""
from pathlib import Path
exec((Path(__file__).parent/'Craft.py').read_text(encoding='utf-8-sig'))
flax='c29c74';wine='732434';slate='313040';thread='dfa651'
def cord(p,q,bend=0,w=1.6,c='825731'):
 def pos(i):return V(p).lerp(V(q),i/12)-Z*(sin(pi*i/12)*bend)
 for i in range(12):beam(pos(i),pos(i+1),w,c)
def rag(a,b,c,d,cloth,fold=4,n=16):
 def g(f,t):
  point=V(a).lerp(V(b),f).lerp(V(d).lerp(V(c),f),t)
  point.y+=fold*(.72*sin(12*pi*f)+.33*cos(7*pi*f))*(.47+.53*t)
  point.z-=(sin(pi*f)*6+abs(sin(7*pi*f))*3)*t
  return point
 for i in range(n):
  f=i/n;h=(i+1)/n
  tone=paint(cloth,.92+sin(i*3.5)*.12+rand(-.10,.08))
  for lo,hi,col in [(0,.055,paint(tone,1.23)),(.055,.94,tone),(.94,1,paint(tone,.72))]:
   face([g(f,lo),g(h,lo),g(h,hi),g(f,hi)],col)
def chest(x,y,z,r=60):
 box(x,y,z+r*.44,r,r*.88,r*.86,'432d21')
 for j in range(5):
  box(x,y-r*.45,z+(j+.5)*r*.172,r,3,r*.168,paint(wood,rand(.81,1.14)))
  box(x+r*.51,y,z+(j+.5)*r*.172,3,r*.88,r*.168,paint(wood,rand(.62,.84)))
 for s in [-1,1]:
  box(x+s*r*.45,y-r*.46,z+r*.43,r*.085,6,r*.92,rim)
  box(x,y-r*.46,z+r*(.425+.398*s),r,7,r*.081,rim)
  beam((x+s*r*.43,y-r*.51,z+r*.1),(x-s*r*.43,y-r*.51,z+r*.79),r*.072,paint(wood,1.28))
  box(x+s*r*.44,y-r*.51,z+r*.09,3,3,3,gold)
 for i in range(6):box(x+r*(i-2.5)/6,y,z+r*.88,r*.16,r*.87,3,paint(rim,rand(.69,1.15)))
def pitcher(x,y,z,r,c):
 for a,b,j,k in [(0,.25,.64,.86),(.25,1,.86,1),(1,1.42,1,.86),(1.42,1.74,.86,.56),(1.74,1.94,.56,.61)]:
  rod(x,y,z+r*a,r*(b-a),r*j,c,r*k,n=15)
 for a,d in [(1.41,.86),(1.27,.924),(1.9,.62),(.2,.86)]:band(x,y,z+r*a,r*d,cream,2.2)
 rod(x,y,z+1.95*r,1,.51*r,night)
def sun(x,y,z,r):
 for a in range(13):
  t=pi*a/12
  beam((x+r*.64*cos(t),y,z+r*.64*sin(t)),(x+r*cos(t),y,z+r*sin(t)),1.7,thread)
 for i in range(10):box(x+(i-4.5)*r/10,y-1,z+1.2,r*.112,2,2.,thread)
 for i in range(7):box(x,y-1,z+1.72*i,2*math.sqrt(max(0,(.49*r)**2-(i*1.72)**2)),2,1.9,thread)
 box(x,y,z-4,2.3*r,3,2,thread)
def point(f,r,z):
 a=f*pi/180;return V((r*sin(a),225-r*cos(a),z))
# Ten stitched panels, drooping between eave poles. Keep the opening between the front guy ropes.
for i in range(10):
 a=i*36-18;b=a+36
 def cover(f,t):
  foot=point(a,246,236).lerp(point(b,246,236),f)
  top=point(a,15,397).lerp(point(b,15,397),f)
  return foot.lerp(top,t)-Z*(sin(pi*t)*30+sin(pi*f)*11*(1-t)+3*sin(f*7*pi)*(1-t))
 for j in range(12):
  f=j/12;g=(j+1)/12
  for k in range(9):
   lo=k/9;hi=(k+1)/9
   col=paint(wine if k else '661728',rand(.87,1.11))
   face([cover(f,lo),cover(g,lo),cover(g,hi),cover(f,hi)],col)
  beam(cover(f,0),cover(g,0),3.5,'c38e50')
  low=cover(f,0)-Z*(28.+sin(f*pi)*16)
  low2=cover(g,0)-Z*(28.+sin(g*pi)*16)
  face([cover(f,0),cover(g,0),low2,low],paint('996953',rand(.88,1.24)))
  beam(low,low2,3.,flax)
 for k in range(8):beam(cover(0,k/8),cover(0,(k+1)/8),3.1,'ac7950')
 p=point(a,230,0);q=point(a,237,250)
 bar(p,q,5.2,'654537',9)
 rod(q.x,q.y,250,13,6,iron,3)
 cord(q,point(a,311,3),4,2.1,'a47a42')
 stake=point(a,311,0);rod(stake.x,stake.y,0,24,3,wood)
 if i:
  for j in range(26):
   def fold(f,t):
    r=234-t*20+sin(10*pi*f)*6+cos(20*pi*f)*2+sin(t*pi)*6
    return point(a,r,4+t*223).lerp(point(b,r,4+t*223),f)
   f=j/26;g=(j+1)/26
   col=paint(flax,rand(.92,1.07)+.146*cos(f*10*pi))
   for lo,hi,dye in [(0,.08,'77503a'),(.08,.10,thread),(.10,.83,col),(.83,1,paint(col,.69))]:
    face([fold(f,lo),fold(g,lo),fold(g,hi),fold(f,hi)],dye)
  if i in (1,9):cord(point(a,246,215),point(b,246,215),52,2.5)
for s in [-1,1]:
 rag((0,-2,217),(s*78,2,217),(s*84,0,5),(s*57,-10,5),flax)
 beam((0,-5,208),(s*58,-13,5),4,paint(wine,.84))
 rod(s*82,-10,0,182,4,umber)
 beam((s*82,-10,170),(s*56,-10,170),4,iron)
 lantern(s*62,-11,117,1.2)
rod(0,225,390,39,6,gold,3);rod(0,225,399,13,13,iron,3)
band(0,225,403,12,thread,3)
# A split battle-standard at the left of the tent entrance.
rag((-182,19,252),(-112,19,252),(-112,16,87),(-182,16,87),wine,2.9)
for x in [-181,-114]:
 beam((x,9,239),(x,9,78),2.5,thread)
 face([(x,12,100),(x,12,61),(-147,12,98)],wine)
 beam((x,12,61),(-147,12,96),2,thread)
beam((-193,17,251),(-100,17,251),4,rim)
sun(-147,5,164,24)
emit('SunPavilion')
# Interior for a household of weavers.
plate([(226*sin(i*pi/12),225-222*cos(i*pi/12)) for i in range(24)],0,3,'84604a')
for i in range(1,10):
 a=i*36-18;b=a+36;h=188 if 2<=i<=8 else 63
 p=point(a,224,4);q=point(b,224,4)
 if 2<=i<=8:rag(p+Z*h,q+Z*h,q,p,'89483a')
 else:beam(p+Z*8,q+Z*8,8,wood)
 hull((p.x+q.x)*.5,(p.y+q.y)*.5,59,138,10,121,radians(i*36))
 rod(p.x,p.y,0,h+8,4,wood)
mat(0,135,4,155,181,wine,thread)
pelt(-89,224,6,'ad8052',1.22)
bed(-87,322,5,wine);bed(72,331,5,slate)
counter(144,197,5,70,84);lantern(142,170,52,.87)
keg(-145,162,5,21,42);chest(-143,222,4,50)
hearth(-89,128,6,25);pitcher(136,131,4,15,'95442a')
emit('SunRoom')
# An indigo lean-to assembled from repurposed mine tarps.
for s in [-1,1]:
 for j in range(14):
  y=-25+j*26
  def tarp(v,t):
   return V((s*(v*177+8),t,225-v*203-16*sin(pi*v)-9*sin((t+25)/364*pi)+sin(t*.22)*2))
  for i in range(12):
   f=i/12;g=(i+1)/12
   col=flax if (3<=i<8 and 4<=j<8 or 8<=i<=10 and 1<=j<4) else slate
   face([tarp(f,y),tarp(f,y+26),tarp(g,y+26),tarp(g,y)],paint(col,rand(.84,1.15)))
  if j%4==0:
   for k in range(10):beam(tarp(k/10,y)+Z*3,tarp((k+1)/10,y)+Z*3,2.4,'966644')
 beam((s*179,-3,0),(0,-3,229),8,wood)
 cord((s*128,-10,74),(s*224,-65,0),4,2.,'d0a266')
 rag((s*12,6,207),(s*78,6,138),(s*164,6,5),(s*54,5,6),'494054')
 rod(74*s,3,0,153,5,wood)
 lantern(s*60,-11,88,.94)
beam((0,-46,228),(0,344,228),9,wood)
emit('IndigoShelter')
box(0,168,2,330,315,3,umber)
mat(0,117,4,148,172,slate,rim)
for s in [-1,1]:
 beam((s*171,0,9),(s*171,328,9),14,wood)
 hull(s*164,165,69,18,329,139)
for k in range(12):
 x=-156+k*26
 rag((x,315,195-abs(x)*1.08),(x+26,315,195-abs(x+26)*1.08),(x+26,315,0),(x,315,0),'836145',1,3)
hull(0,321,64,326,16,128)
bed(-83,216,4,'5a4e53');hearth(93,143,4,22)
chest(82,269,4,59);keg(127,213,4)
lantern(87,263,58,.93);pelt(-84,89,5,flax,.86)
emit('MineRoom')
# Camp props and partial framing elements.
# OreCart, Stores and Stool are exported by Cargo.py.
hearth(0,0,0,47)
hull(0,0,23,82,82,58)
emit('Supper')
for x in [-163,163]:rod(x,0,0,163,4,wood)
cord((-163,0,154),(163,0,154),32,2,'703d27')
for x,w,h,c in [(-128,39,62,flax),(-65,56,79,'c9b39b'),(1,51,58,wine),(63,48,71,'a29a89'),(121,39,87,slate)]:
 def l(t):return 154-32*sin(pi*(t+163)/326)
 a=x-w/2;b=x+w/2
 rag((a,0,l(a)),(b,0,l(b)),(b+4,-7,l(b)-h),(a+2,-9,l(a)-h),c,3.)
 for i in [a+4,b-5]:box(i,0,l(i),3,5,11,wood)
emit('Laundry')
for i in range(5):
 x=-192+i*96
 rod(x,0,-8,rand(76,94),6,wood,5,n=6)
 if i:
  for t in [34,67]:beam((x-98,-5,t+rand(-5,6)),(x+3,-5,t+rand(-5,5)),7,paint(wood,rand(.7,1.1)))
  if i==2:beam((x-91,-10,10),(x,-10,63),6,rim)
emit('Rail')
for j in range(3):
 for i in range(54):
  x,y=rand(-44,44),rand(-23,23)
  for k in range(4):beam((x,y,-2),(x+rand(-14,14),y+rand(-15,14),rand(6,32)),1.65,choice(['b98847','cfac69','86723c','9b884d','55492d']))
 if j==1:
  for i in range(16):
   x,y=rand(-33,33),rand(-22,22)
   q=(x+rand(-12,12),y,rand(33,65))
   beam((x,y,0),q,3,'505425')
   for k in range(7):box(q[0]+rand(-4,4),q[1]+rand(-5,5),q[2]+rand(-14,6),5,5,7,choice(['8c2838','ad3039','bb4644','762c36']),rand(0,3))
 if j==2:
  for i in range(16):
   x,y=rand(-65,65),rand(-45,45)
   rod(x,y,-5,rand(7,20),rand(4,21),choice(['935e42','80533e','986749','b28362']),rand(2,9),n=6)
 emit('Scrub'+str(j))
for i in range(100):
 x,y=rand(-108,108),rand(-88,88)
 r=rand(1,7)
 rod(x,y,-1,rand(1.5,5),r,choice(['81523c','986345','c69869','573326']),r*.6,n=6)
emit('Scree')
for x in [-176,176]:
 rod(x,0,-8,243,6,wood,5,n=7)
 lantern(x,-11,119,1.55)
 cord((x,0,224),(x*1.43,-65,2),8)
 rod(x,259,-8,291,6,wood,5,n=7)
 beam((x,259,216),(x*.74,259,264),5,wood)
 beam((x,259,214),(x,208,258),5,wood)
 beam((x,0,219),(x,259,270),5,wood)
 for z in (257,263,278):rod(x,259,z,4,7,thread,n=8)
for x in range(-176,176,44):
 beam((x,259,254+x*x*.0005),(x+44,259,254+(x+44)**2*.0005),5,wood)
for j in range(20):
 x=-180+18*j
 for k in range(4):
  def aw(f,g):return (f,g*66,209+f*f*.0005+g*13)
  face([aw(x,k),aw(x+18,k),aw(x+18,k+1),aw(x,k+1)],paint(wine,rand(.71,1.2)))
 z=aw(x,0)[2]
 face([(x,0,z),(x+18,0,z),(x+18,0,z-29),(x,0,z-25)],paint('742e33',rand(.8,1.21)))
emit('Shade')
box(0,0,0,100,100,100,'aa805f');hull(0,0,0,100,100,100)
emit('TileLoess')
# A texture-mapped vertical card beyond the rear edge.
face([(-3600,0,-1630),(3600,0,-1630),(3600,0,1550),(-3600,0,1550)],'ffffff')
emit('Valley')

# Salvaged iron posts and amber ceramic collars on the boundary of Rediit.
# The beam is provided by the level, independently of this silhouette.
for z,r,h,col in [(-84,24,92,'493a30'),(6,27,8,'785034'),(14,22,11,'29232b'),(25,18,18,'724333'),(43,15,144,'28232b'),(181,16,19,'483531'),(199,18,5,'ad6b41'),(204,16,6,'382627')]:
 rod(0,0,z,h,r,col,n=8)
for i in range(8):
 a=pi*i/4
 box(14*cos(a),14*sin(a),112,4,4,133,'73503a',a)
for k in [51,102,150,192]:
 rod(0,0,k-6,14,16,'181727',n=8)
 rod(0,0,k+6,3,18,'b17c4c',n=8)
 rod(0,0,k-4,6,17,'ed3030',g=.68,n=8)
rod(0,0,210,9,10,'ff4636',8,.82,n=8)
rod(0,0,219,6,11,'392b2a',3,n=8)
for i in [-1,1]:
 beam((i*28,0,9),(i*13,0,63),5,'483533')
 box(i*8,-16,113,3,2,65,iron)
box(0,-16,113,3,3,49,'ff2b2f',g=.96)
emit('FencePost')

# The root silhouettes are drawn in Aseprite. Read the actual frame pixels, merge horizontal
# runs of the same ink and step them in depth. No resampling or smoothing of the edges.
atlas=json.loads((out/'RootPixels.json').read_text())
for number,rows in enumerate(atlas['frames']):
 for row,px in enumerate(rows):
  x=0
  while x<len(px):
   j=x+1
   while j<len(px) and px[j]==px[x]:j+=1
   c=int(px[x],16)
   if c:
    z=(33-row)*1.36
    box((x+j-64)*.765,z*.19-c*.48,z,(j-x)*1.53,3+c*.72,1.41,atlas['colors'][c-1])
   x=j
 for t in range(11):
  x=choice([-1,1])*rand(14,42)
  rod(x,rand(-6,10),-2,rand(4,11),rand(3,7),choice(['754934','845439','ac784e','54352d']),rand(1.5,4),n=6)
 emit('Root'+str(number+1))
# Wayfinding at the start of the track and at the fork.
# SouthGate.py now paints and exports TrailLamp. Keep the old seven
# cloth and three pedestal draws in the seed stream for the later scenery.
for _ in range(10):rand(0,1)
rod(0,0,-3,182,7,'5e3929',6)
for z in [28,91,155,177]:band(0,0,z,7,iron,3)
rod(0,0,176,16,7,wood,1)
for s in [-1,1]:
 z=123-26*s
 box(12*s,-8,z,110,8,38,wood)
 box(12*s,-13,z,103,3,30,slate if s==1 else wine)
 for k in range(2):beam((64*s,-12,z+(-1)**k*18),(84*s,-12,z),7,rim)
 for x in [-33,57]:pin(s*x,-17,z)
 for k in [-1,1]:beam((s*35,-18,z+8*k),(s*47,-18,z),3,cream)
 if s==1:
  for j in range(19):
   half=math.sqrt(max(0,7**2-(j-7)**2)) if j<=7 else 7-(j-7)*.59
   box(10,-17,z-9+j,half*2+1.,3,1.1,'7bddd0')
 else:
  for h in range(4):box(-8,-17,z-8+h*4,22+h*2,3,3,thread)
  for j in range(3):box(-17+9*j,-17,z+8,6,3,5,cream)
lantern(0,-8,177,1.1)
emit('Sign')
# Sand-coloured, irregular tread stones used selectively on the main trail.
for j in range(3):
 for i in range(8):
  x,y=rand(-57,57),rand(-26,26)
  w=rand(6,23);d=rand(4,14)
  poly=[(x+math.cos(k*pi/3)*w*rand(.7,1.15),y+math.sin(k*pi/3)*d*rand(.8,1.18)) for k in range(6)]
  plate(poly,-1,rand(2,4),choice(['c58d5c','8e5b39','bd8d60','dfa66d','ad784f']))
 emit('Track'+str(j))
# A stall has depth behind the merchant and a road-facing display for the pixel goods.
for i,color in enumerate(['834136','39605b','aa7236']):
 for s in [-1,1]:
  for a in [0,128]:
   rod(s*112,a,-6,191+a*.27,5,wood,4)
   band(s*112,a,155+a*.27,5,gold,2)
  beam((s*112,0,168),(s*112,128,209),7,wood)
  beam((s*112,0,120),(s*112,63,188),5,wood)
  lantern(s*107,-4,108,1.18)
 beam((-126,0,177),(126,0,177),9,wood)
 beam((-119,128,213),(119,128,213),9,wood)
 for n in range(12):
  x=-132+n*22;col=cream if n%2 else color
  for k in range(5):
   def top(v,t):return (v,t,178+.29*t-8*sin((t+20)*pi/175)+5*sin(v*.08))
   y=k*35-20
   face([top(x,y),top(x+22,y),top(x+22,y+35),top(x,y+35)],paint(col,rand(.85,1.04)))
  face([top(x,-20),top(x+22,-20),(x+22,-21,148),(x+11,-21,142),(x,-21,148)],col)
 for j in range(9):box(-88+22*j,-28,35,21,63,69,paint('623f2c',rand(.86,1.24)))
 for z in [9,54]:box(0,-61,z,215,8,8,rim)
 counter(0,-27,0,211,78,76)
 rag((-97,-71,75),(98,-71,75),(97,-71,35),(-97,-71,35),color,1,24)
 for j in range(11):gem(-80+16*j,-77,57,4.5,thread)
 hull(0,30,68,225,171,128)
 emit('Stall'+str(i))
# Water main and valve pedestal.
for i in range(5):
 x=80*i-160
 bar((x-41,0,14),(x+41,0,14),12,'995130',12)
 bar((x-41,0,14),(x-33,0,14),16,iron,12)
 bar((x-38,0,14),(x-36,0,14),17,thread,12)
 if i%2==0:box(x,0,7,18,38,14,wood)
rod(0,0,14,38,11,'945231')
arc(0,-3,63,21,ruby,5,0,2*pi)
for n in range(6):beam((0,-3,63),(21*cos(n*pi/3),-3,63+21*sin(n*pi/3)),3,iron)
emit('WaterMain')
# Dyers' shelters, with their own material swatches, doors and rain flaps.
for src,suffix,colors in [('IndigoShelter','Ochre',('ba6a3c','814426','d19b5c')),('SunPavilion','Pine',('325650','376354','80a78a'))]:
 original=bpy.data.objects['SM_RC2_'+src].data
 sw=original.color_attributes['Preview']
 for f in original.polygons:
  if f.material_index==1:lantern_faces.add(len(faces))
  c=sw.data[f.loop_start].color_srgb
  r,g,b=c[0],c[1],c[2]
  chosen=paint((round(r*255),round(g*255),round(b*255)))
  if src=='SunPavilion' and r>.26 and r>g*1.85 and b>g*1.14:chosen=paint(colors[0],r*2.15)
  if src=='IndigoShelter' and b>r*1.12 and b>g*1.1:chosen=paint(colors[0],b*3.65)
  pos=[tuple(v*100 for v in original.vertices[i].co) for i in f.vertices]
  face(pos,chosen,1.-original.uv_layers[2].data[f.loop_start].uv.y)
 emit(src+suffix)

# Spread out the kit for inspection only after exporting local-space FBXs.
(out/'Geometry.json').write_text(json.dumps(meta,indent=2))
mat_preview=bpy.data.materials.get('Swatches') or bpy.data.materials.new('Swatches')
mat_preview.use_nodes=True
nodes=mat_preview.node_tree.nodes
col=nodes.new('ShaderNodeVertexColor')
col.layer_name='Preview'
mat_preview.node_tree.links.new(col.outputs['Color'],nodes.get('Principled BSDF').inputs['Base Color'])
for index,k in enumerate(meta):
 n='SM_RC2_'+k;obj=bpy.data.objects[n]
 if not obj.data.materials:obj.data.materials.append(mat_preview)
 delta=V(((index%9)*16,(index//9)*26,0))
 obj.location+=delta
 for child in [o for o in scene.objects if o.name.startswith('UCX_'+n+'_')]:
  child.location+=delta
for space in (a.spaces.active for a in bpy.context.screen.areas if a.type=='VIEW_3D'):
 space.shading.color_type='VERTEX'
 space.region_3d.view_location=(62,84,1)
 space.region_3d.view_distance=180
 space.overlay.show_floor=False
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Overlook.blend'))
