import unreal as u,json,runpy
from pathlib import Path
D=Path('E:/ReditusBuilds/Observatory')
A=Path('D:/Cloned Reditus/ReditusV.4.27/ArtSource/CampOverlook')
assert Path(u.SystemLibrary.get_project_directory()).resolve()==D/'Game'
L=u.EditorAssetLibrary
E=u.EditorLevelLibrary
V,R=u.Vector,u.Rotator
def log(*args):u.log('OBSERV '+' '.join(str(x) for x in args))
def put(name,obj):(D/(name+'.json')).write_text(json.dumps(obj,default=str),encoding='utf8')
def nm(o):return o.get_name() if o else ''
def vec(v):return [round(x,3) for x in v.to_tuple()]
def tf(a):return [vec(a.get_actor_location()),vec(a.get_actor_rotation()),vec(a.get_actor_scale3d())]
def ep(o,k,f=None):
 try:return o.get_editor_property(k)
 except:return f
dst='/Game/CampOverlook'
level=dst+'/RediitCampOverlook'

level='/Game/maps/RediitCampV2'
assert E.load_level(level)
world=E.get_editor_world()
def cast(world):
 d={}
 for a in E.get_all_level_actors():
  d[nm(a)]=[a.get_actor_label(),nm(a.get_class()),*tf(a),str(a.get_folder_path()),[str(q) for q in a.get_editor_property('tags')],nm(a.get_attach_parent_actor()),ep(a,'hidden'),a.get_actor_enable_collision(),[vec(v) for v in a.get_actor_bounds(False)]]
 return d

import math
aa={nm(a):a for a in E.get_all_level_actors()}
kit=runpy.run_path(str(A/'Import.py'))
setp=kit['setp']
def tags(a,*more):
 a.modify()
 setp(a,tags=list(dict.fromkeys([str(t) for t in ep(a,'tags')]+list(more))))
def at(a,x,y,z):
 a.modify()
 a.set_actor_location(V(x,y,z),False,True)
def model(a,n,collide=False):
 a.modify()
 comp=a.static_mesh_component
 comp.modify()
 asset=L.load_asset(n if n.startswith('/') else dst+'/Art/SM_RC2_'+n)
 assert asset,n
 setp(comp,static_mesh=asset,override_materials=[])
 comp.set_collision_profile_name('BlockAll' if collide else 'NoCollision')
 comp.set_collision_response_to_channel(u.CollisionChannel.ECC_CAMERA,u.CollisionResponseType.ECR_IGNORE)
 comp.set_cast_shadow(True)
 a.set_actor_enable_collision(collide)
def raised():
 tile,=[a for a in aa.values() if isinstance(a,u.TileMapTerrainActor)]
 tags(tile,'RC_Ridge')
 before=set((k.x,k.y,k.z) for k in ep(tile,'occupied_blocks'))
 add=set()
 def column(x,y,h):
  for z in range(-4,h+1):
   if (x,y,z) not in before:add.add((x,y,z))
 # Buttresses alternate with eroded gullies. Reach outward from the old bluff.
 peaks=[(-46,-18,6,6,6),(-47,-8,9,6,9),(-45,1,5,6,6),(-49,9,10,8,9),(-44,16,5,5,7),(-46,22,7,6,5),(-49,31,9,8,10),(-45,40,6,6,8),(-48,47,4,5,6)]
 for j in range(-24,49):
  for i in range(-55,-39):
   if i>-41 and (j%13 not in [0,1,7]):continue
   ridge=max(h*(1-math.hypot((i-x)/w,(j-y)/d)) for x,y,h,w,d in peaks)
   edge=.49*math.sin(i*.89+j*.71)+.42*math.cos(i*1.76-j*.92)+.19*math.cos(i*2.61+j*.4)
   vein=1.9-.41*abs(i+45+1.4*math.sin(.4*j))+edge
   h=round(max(vein,min(ridge+edge,.6*ridge+1.15)))
   if -46<=i<=-42:h=max(h,0)
   if -49<=i<=-40 and -21<=j<47:
    h=max(h,round(min(1.65,(-i-40)*.66)+.66*math.cos(j*.42+i*.09)+.48*math.sin(j*.9-i)))
   if h>=0:column(i,j,h)
 # Break thin one-cell spires into broader stepped crests.
 for z in range(10,1,-1):
  for i,j,k in sorted(list(add)):
   if k!=z:continue
   if sum((i+dx,j+dy,k) in add for dx,dy in ((1,0),(0,1),(-1,0),(0,-1)))<2:add.discard((i,j,k))
 # East shoulder. A two-cell bore under a solid lintel, stepped pillars at the working face.
 for j in range(-22,-13):
  for i in range(24,41):
   h=round(max(7.4-1.26*math.hypot(i-29,j+18),5.6-.97*math.hypot(i-35,j+17),3.2-math.hypot(i-38,j+18))+.56*math.sin(i*1.62+j))
   h=min(h,5)
   if 29<=i<=32 and j<=-15:h=max(h,3)
   if j==-14 and 29<=i<=32:h=0
   if h>0:column(i,j,h)
 for j in (-16,-15):
  for i in (30,31):
   add.discard((i,j,1));add.discard((i,j,2))
 # Two spurs on each side of the rails leave a lane for the crew.
 for i,j,h in [(26,-14,2),(27,-14,3),(28,-14,2),(28,-13,2),(28,-12,1),(28,-11,1),
 (28,-9,1),(29,-9,1),(29,-8,1),(29,-7,1),(33,-14,2),(34,-14,3),(35,-14,3),(36,-14,2),
 (34,-13,2),(34,-12,1),(35,-12,1),(36,-12,1),(36,-11,2),(36,-10,1),
 (34,-9,1),(34,-8,1),(35,-8,1),(35,-7,1),(35,-6,1)]:
  column(i,j,h)
 (D/'Game/Saved/WestHeights.txt').write_text('\n'.join('%d %d %d'%k for k in sorted(add)))
 u.SystemLibrary.execute_console_command(world,'Camp.Town terrain')
 after={(k.x,k.y,k.z) for k in ep(tile,'occupied_blocks')}
 assert after==before|add,(len(after),len(before),len(add))
 log('ridge',len(before),len(add),len(after))
 # Keep outlying shrubs and track debris on their new ground surface.
 tops={}
 for x,y,z in add:tops[x,y]=max(z,tops.get((x,y),0))
 for k,a in aa.items():
  if not k.startswith(('Court_RCT_HeremusFoliage','Court_RCScree','Court_RCScrub')):continue
  x,y,z=vec(a.get_actor_location())
  rise=tops.get((math.floor(x/100),math.floor(y/100)),0)
  if rise>0:at(a,x,y,z+rise*100)
kit['import_kit']('TownGeometry.json',True,only=['RoomWidow','RoomDrones','RoomCistern'])
kit['material']('Surround')
for suffix in ['Widow','Drones','Cistern']:
 model(aa['RCStone'+suffix],'Room'+suffix,True)
raised()
u.SystemLibrary.execute_console_command(world,'Camp.Town doors')
log('terrain and threshold pass')
laundry=kit['material']('Laundry')
cowmat=L.load_asset('/Paper2D/MaskedUnlitSpriteMaterial')
assert cowmat
for k,a in aa.items():
 if nm(a.get_class())=='Cow_C':
  tags(a,'RC_Herd')
  c=a.get_component_by_class(u.PaperFlipbookComponent)
  c.modify()
  c.set_material(0,cowmat)
  log('herd',k,nm(c.get_material(0)))
 if a.get_actor_label()=='RC | Laundry':
  a.modify()
  c=a.static_mesh_component
  c.modify();c.set_material(0,laundry)
  setp(c,bounds_scale=1.18)
 if k=='Court_RCLateafternoon_0':
  # Carry the original camp's beam bloom without changing the shared cue or material.
  s=ep(a,'settings')
  for field,value in [('bloom_threshold',-1.),('bloom_intensity',1.),('bloom_method',u.BloomMethod.BM_SOG)]:
   s.set_editor_property('override_'+field,True)
   s.set_editor_property(field,value)
  a.modify()
  a.set_editor_property('settings',s)
 if isinstance(a,u.Light):
  c=a.get_component_by_class(u.LightComponent)
  a.modify();c.modify()
  if c.get_editor_property('mobility')!=u.ComponentMobility.MOVABLE:
   c.set_mobility(u.ComponentMobility.MOVABLE)
   setp(c,cast_shadows=False)
  if a.actor_has_tag('RC_Retired'):setp(c,intensity=0.,cast_shadows=False)
  if k=='Court_RCRakinglight0_0':
   # The field camera looks down -Y. Send cast shadows northeast (+X, -Y).
   a.set_actor_rotation(R(0,-47,-45),True)
   setp(c,cast_shadows=True,cast_dynamic_shadows=True,dynamic_shadow_distance_movable_light=3500.,dynamic_shadow_cascades=2,shadow_bias=.48,intensity=3.35)
  if k=='Court_RCRakinglight1_1':
   a.set_actor_rotation(R(0,-38,-105),True)
   setp(c,intensity=1.77)
 if 'Roses' in k and k.startswith('Court_RCRoses'):
  model(a,'FlowerBed'+k.split('Roses')[1][0],True)
  a.set_actor_label('RC | Rose bed')
 if k.startswith("Court_RCT_HeremusFoliage") and 2880<a.get_actor_location().x<3340 and -1410<a.get_actor_location().y<-585:
  p=a.get_actor_location();at(a,p.x+820,p.y,p.z)
 if k.startswith('Court_RCMarket_Fruitbox_'):
  assert E.destroy_actor(a)
log('lights and garden')
# Snap existing gardens to the same axes as the North.py placement pass.
benches=[a for a in E.get_all_level_actors() if a.get_actor_label()=='RC | CourtBench']
assert len(benches)==2
for bench in benches:
 yaw=90 if bench.get_actor_location().x>0 else -90
 bench.modify()
 bench.set_actor_rotation(R(0,0,yaw),True)
at(aa['RediitWoman11_2'],317,-1092,43.75)
# Preserve the actors bound to the family sequences.
shells=[a for a in E.get_all_level_actors() if a.actor_has_tag('RC_Household')]
rooms=[a for a in E.get_all_level_actors() if a.actor_has_tag('RC_Interior')]
assert len(shells)==12 and len(rooms)==15
for sh in shells:
 room,=[a for a in rooms if (a.get_actor_location()-sh.get_actor_location()).length()<3]
 idx=int(room.get_actor_label().split('|')[1].strip().split()[-1])
 kind=['Loom','Gear','Kiln','Loom','Kiln','Hide','Gear','Hide','Gear','Hide','Kiln','Loom'][idx-1]
 geo=('Long' if sh.actor_has_tag('RB_Pavilion') else 'Row')+kind
 model(sh,'House'+geo)
 model(room,'Room'+geo,True)
 if nm(sh) not in ('untitled1_2','untitled6'):sh.set_actor_label('RC | Dwelling %02d | '%idx+kind)
 room.set_actor_label('RC | Interior %02d | '%idx+kind)
 tags(sh,'RC_RuinHome')
for ix,(name,key) in enumerate([('ArmorShop','ShopCharacter2_5'),('ItemShop','ShopCharacter3'),('WeaponShop','ShopCharacter_2')]):
 old=json.loads((D/'BazSurvey.json').read_text())
 base=old[name]
 stall=aa['Court_RCStall%d_%d'%(ix,100+3*ix)]
 x,y,z=vec(stall.get_actor_location())
 model(stall,'/Game/Art/RediitBazaar/Meshes/SM_RediitBazaar_'+name,True)
 stall.set_actor_scale3d(V(*base[2]))
 stall.set_actor_label('RC | '+name)
 tags(stall,'RC_MarketCanopy')
 rel=[q-p for p,q in zip(base[0],old[key][0])]
 at(aa[key],x+rel[0],y+rel[1],rel[2])
log('dwellings and bazaar')
model(aa['RCQuarry'],'Adit',True)
at(aa['RCQuarry'],3100,-1400,0)
for i,(x,y,sign) in enumerate([(2745,-1160,1),(2845,-748,1),(3345,-1160,1),(3755,-1018,-1),(2745,-863,1),(3445,-642,1),(3345,-824,1)]):
 a=aa['RediitMiningMan'+(str(i+2) if i<6 else '_2')]
 at(a,x,y,a.get_actor_location().z)
 a.set_actor_rotation(R(0,0,180 if sign<0 else 0),True)
for k,(x,y) in zip(['RCCampstores','RCCampstores_19','RCCampstores_21','RCCampstores_23'],[(2540,-1240),(3900,-1250),(3238,-1335),(3760,-708)]):at(aa[k],x,y,0)
log('mine face')
runpy.run_path(str(A/'Outskirts.py'))['audit'](world)
assert E.save_current_level()
put('TownSaved',cast(world))
log('TOWN SAVED')

