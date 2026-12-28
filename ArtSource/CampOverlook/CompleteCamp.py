"""Build V2 from the isolated copies of the story level and approved courtyard.
Requires the staging commands Camp.Restore and Camp.Layout, with the level open
at its final package path. Build static navigation after saving this level.
"""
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

import re,collections
def metadata(k):return json.loads((D/(k+'.json')).read_text(encoding='utf-8-sig'))
source=metadata('Rdetail')
data=metadata('bindingsRediitCampV2')
actors={nm(a):a for a in E.get_all_level_actors()}
bindings={k for lst in data.values() for label,keys in lst if keys for k in keys}
refs=set(re.findall(r'@([\w]+)',(D/'Game/Saved/StoryNodes.tsv').read_text()))
assert len(refs)==137 and refs.issubset(actors) and bindings.issubset(actors)
grid=runpy.run_path(str(A/'Grid.py'))
mesh,spawn,setp=[grid[k] for k in ('mesh','spawn','setp')]
u.SystemLibrary.execute_console_command(world,'Camp.Restore join')
court=[a for a in E.get_all_level_actors() if nm(a).startswith('Court_')]
def tags(a,*ts):setp(a,tags=list(dict.fromkeys([str(t) for t in ep(a,'tags',[])]+list(ts))))
def at(a,x,y,z):
 a.modify()
 a.set_actor_location(V(x,y,z),False,True)
def block(a,b=True):
 c=a.static_mesh_component
 c.set_collision_profile_name('BlockAll' if b else 'NoCollision')
 c.set_collision_response_to_channel(u.CollisionChannel.ECC_CAMERA,u.CollisionResponseType.ECR_IGNORE)
 a.set_actor_enable_collision(b)
def model(a,name,b=True):
 a.modify()
 setp(a.static_mesh_component,static_mesh=mesh(name),override_materials=[])
 block(a,b)
def add(n,x,y,z=0,b=True,label=None):
 a=spawn(world,u.StaticMeshActor,x,y,z,label or n,'Households')
 model(a,n,b)
 return a
def named(label):
 return next(a for a in court if a.get_actor_label()=='RC | '+label)
def plume(x,y,z,kind,scale):
 a=spawn(world,u.Emitter,x,y,z,'Furnace '+kind,'Outdoor fires')
 c=a.get_component_by_class(u.ParticleSystemComponent)
 c.set_template(L.load_asset('/Game/Particles/P_'+kind))
 a.set_actor_scale3d(V(scale,scale,scale))
 tags(a,'RC_Plume','RC_'+kind)
def kill(a):
 assert E.destroy_actor(a),nm(a)
def off(a):
 a.modify()
 a.set_actor_hidden_in_game(True)
 a.set_actor_enable_collision(False)
 a.set_folder_path('Overlook/Story/Archive')
 tags(a,'RC_Retired')
def shellmatch(x,y,t):
 return next(a for a in court if a.actor_has_tag(t) and abs(a.get_actor_location().x-x)<1 and abs(a.get_actor_location().y-y)<1)
for a in list(court):
 if isinstance(a,u.PlayerStart) or (nm(a.get_class())=='PaperFlipbookActor' and not a.actor_has_tag('RC_GardenTree')):
  court.remove(a)
  kill(a)
# The cutscene visibility tracks still target the original two shell actors.
tents=[
 (-443,-10,'SunPavilion','Saffron','untitled1_2'),
 (522,-170,'IndigoShelter','Indigo',None),
 (-630,1050,'IndigoShelterOchre','Ochre',None),
 (660,1110,'IndigoShelter','Pine',None),
 (-1340,2900,'SunPavilionPine','Pine','untitled6'),
 (-520,2810,'IndigoShelter','Indigo',None),
 (1020,2980,'SunPavilion','Ochre',None),
 (1570,2860,'IndigoShelterOchre','Saffron',None),
 (-2710,520,'IndigoShelterOchre','Ochre',None),
 (-2360,2330,'SunPavilionPine','Indigo',None),
 (2130,2400,'IndigoShelter','Saffron',None),
 (3080,3670,'SunPavilion','Pine',None)]
kept=set()
for i,(x,y,n,t,old) in enumerate(tents):
 big=n.startswith('Sun')
 variant=('Round' if big else 'Lean')+t
 if i<8:
  shell=shellmatch(x,y,'RB_Shell')
  room=shellmatch(x,y,'RB_Detail')
  model(room,variant)
 else:
  shell=add(n,x,y,0,False)
  room=add(variant,x,y)
 if old:
  court.remove(shell)
  kill(shell)
  shell=actors[old]
  kept.add(old)
  shell.modify()
  shell.set_actor_rotation(R(),True)
  shell.set_actor_scale3d(V(1,1,1))
  at(shell,x,y,0)
  model(shell,n,False)
  shell.set_actor_hidden_in_game(False)
  shell.set_folder_path('Overlook/Households')
 if not old:shell.set_actor_label('RC | Canvas %02d | '%(i+1)+n)
 room.set_actor_label('RC | Interior %02d | '%(i+1)+variant)
 tags(room,'RB_Detail','RC_Interior')
 tags(shell,'RB_Shell','RB_Pavilion' if big else 'RB_Awning','RC_Household')
for n,inside,t in [('WidowRuin','StoneWidow','RB_Salvage'),('DroneRuin','StoneDrones','RB_Salvage'),('WaterHouse','StoneCistern','RB_Stores')]:
 a=named(n)
 tags(a,'RB_Shell',t)
 block(a,False)
 x,y,z=vec(a.get_actor_location())
 tags(add(inside,x,y),'RB_Detail','RC_Interior')
# Old loot IDs and all interaction components belong to the new layout.
for a in court:
 if not a.actor_has_tag('RC_Loot'):continue
 x,y,z=vec(a.get_actor_location())
 for tx,ty,n,t,old in tents[8:]:
  if abs(tx-x)<330 and ty-465<y<ty+15:at(a,tx+(350 if x>tx else -350),ty+35,z)
 if 2770<x<3680 and -10<y<695:at(a,x,764+abs(x-3200)*.24,z)
add('Quarry',3120,-1410)
add('Smithy',2300,150)
add('Byre',3250,340)
add('Privy',-980,-1777)
add('Chess',-828,-882)
plume(2218,223,361,'Smoke',.39)
log('placed households')
# Old ground at -343. Local positions preserve relative camera and character motion.
places={}
def place(k,x,y,z=None):
 assert k in actors,k
 places[k]=(x,y,z if z is not None else min(54,max(38,source[k][2][2]+343)))
def assign(keys,coords):
 keys=keys.split()
 assert len(keys)==len(coords),(keys,coords)
 for k,p in zip(keys,coords):place(k,*p)
assign('PlayerStart_1 PlayerStart2_3 PlayerStart4_6 PlayerStart5_3 PlayerStart7_3',
 [(10,758,79),(1650,-1294,272),(-1155,1825,77),(1655,-1970,1590),(2130,654,79)])
assign('BP_Forge_2 P_ForgeDip_Firey_2 BlackSmith_Forge_01_2 Herdsman_4 BoyChild2_8',
 [(2325,392,39),(2318,392,55),(2300,328,0),(2515,559,41),(2850,875,45)])
assign('Cow2 Cow3 Cow4 Cow5 Cow6 Cow7 Cow8 Cow_2',[(2955,121),(3210,125),(3526,106),(3050,319),(3325,290),(3523,445),(2955,521),(3240,529)])
assign('RediitMiningMan2 RediitMiningMan3 RediitMiningMan4 RediitMiningMan5 RediitMiningMan6 RediitMiningMan7 RediitMiningMan_2',[(2780,-1092),(2930,-988),(3307,-1190),(3595,-1050),(2844,-710),(3440,-711),(3112,-940)])
assign('Pickaxe PickAxeAudioVolume',[ (3100,-1140,16),(3100,-1060,62)])
assign('BP_SavePoint_2 BP_FastTravel2 BP_FastTravel_2 BP_QuestNPC_New_2 BP_MainQuestNPC_2 BP_TrainingDummy_2',[(333,363,0),(2095,534,24),(-1740,1613,24),(2665,-468),(-2400,-1090),(-3080,1020,46)])
assign('ShopCharacter2_5 ShopCharacter3 ShopCharacter4 ShopCharacter_2',[(-1530,1492,80),(-1180,1474,82),(-752,1640,42),(-810,1410,78)])
assign('GirlByTheWell_2 OldManLoot_2 ChildlessLootWoman_5 WidowWithShotgun_2 PimpOutMyDroid_2',[(1090,1763),(1687,1683),(1632,1393),(-1350,-1333),(-2645,-1568)])
assign('IdleDrone1_2 IdleDrone2 IdleDrone4_5 IdleDrone5_7 IdleDrone6 IdleDrone7 IdleDrone_2',
 [(-2430,-1532,74),(-2725,-1470,67),(-2705,-1657,74),(-2545,-1678,82),(-2334,-1120,69),(-2761,-1195,70),(-2798,-1342,68)])
assign('Generator2 Generator3 Generator_2 ComupterTerminal2 ComupterTerminal_2', [(-932,-448,40),(-1754,1421,40),(-2916,-1405,39),(-2374,-1305,58),(-745,-314,42)])
assign('GirlChild_2 BoyChild_2 RediitWoman11_2 RediitDog_2 GirlChild2_2',[(-904,-882,60),(-751,-882,60),(317,-1092,43.75),(352,1118),(-931,3066)])
assign('AugustusWife_2 Theresa2_2 TheresasFather_2 RediitOldWoman1_2 BadShotGirl_2 Ivebeensaving_2 SawedOffBoy1_2 ScrapSwordBoy_2 BigFather_2',
 [(-379,-238),(-1489,2560),(-1310,2640),(-1253,2752),(-2484,2166),(-2165,2429),(-2330,2177),(-2240,2120),(-2426,2005)])
assign('RediitMan10 RediitMan11_5 RediitMan12_2 RediitMan13_8 RediitMan15_11 RediitMan1_2 RediitMan6_2 RediitMan7_5 RediitMan8 RediitMan9',
 [(-117, -229),(-208,-122),(-1731,-991),(-668,865),(-1275,1744),(475,-287),(43,-185),(-2701,341),(1058,2786),(3070,3484)])
assign('RediitWoman2_2 RediitWoman3_2 RediitWoman4_4 RediitWoman6_2 RediitWoman_2 RediitWomanWBaby5_2',
 [(-2211,2084),(1900,-2015,1544),(1331,2943),(2176,2256),(1012,-517),(-1940,-739)])
assign('ChiefHunter_2 HunterInTent_2 SweaterMom_2',[(1660,3020),(1525,2720),(707,952)])
assign('BP_PushPawn_2 BP_PushPawn_Pickup_2 BP_PushPawn_Pickup2_7 BP_PushPawn_Pickup3_9 BP_PushPawn_Pickup4_11',
 [(3041,1720,60),(3205,1741,31),(3205,1741,95),(3199,1954,27),(3206,1742,156)])
assign('Door_2 TriggerVolume6_3 TriggerVolume32_3 skinnydoornorth2_2 NavMeshBoundsVolume_1',[(0,-1642,45),(-45,-1505,12),(0,4120,135),(0,4360,32),(0,1150,101)])
assign('skinneydooreastwest_2 skinnydoornorth_2',[(1650,-1546,232),(1650,-2130,1540)])
actors['NavMeshBoundsVolume_1'].set_actor_scale3d(V(42,38,19))
actors['TriggerVolume32_3'].set_actor_scale3d(V(5,.48,2))
actors['skinnydoornorth2_2'].set_actor_rotation(R(0,0,90),True)
for k in ('New Location','OldLocation'):actors['RCHighPriest-return'].set_editor_property(k,V(0,-1498,45))
for comp in actors['Door_2'].get_components_by_class(u.PrimitiveComponent):
 if isinstance(comp,(u.StaticMeshComponent,u.PaperFlipbookComponent)):
  comp.set_hidden_in_game(True,False)
  comp.set_collision_profile_name('NoCollision')
# Place the households off the first patrol waypoint so the AI has a clear first move.
paths={
 'PatrolPath2_2':[(-100,592),(138,620),(128,1310),(-126,1274)],
 'PatrolPath3_9':[(-1599,1857),(-824,1847),(-780,2088),(-1690,2096)],
 'PatrolPath4_13':[(2110,1868),(2508,1812),(2606,1120),(2117,1161)],
 'PatrolPath5_22':[(-2080,-672),(-2058,96),(-1752,181),(-1750,-708)],
 'PatrolPath6_2':[(2952,997),(3440,1079),(3455,1306),(2900,1244)],
 'PatrolPath7_2':[(-78,2247),(322,2254),(307,3226),(-127,3249)],
 'PatrolPath_7':[(2519,-645),(2510,-88),(3203,-166),(3270,-538)]}
for k,p in paths.items():
 x=sum(q[0] for q in p)/4
 y=sum(q[1] for q in p)/4
 place(k,x,y,3)
 actors[k].set_actor_rotation(R(),True)
 actors[k].set_actor_scale3d(V(1,1,1))
 setp(actors[k],PathPoints=[V(i-x,j-y,0) for i,j in p])
starts={'FriendlyMovingNPC10_2':(-111,2850),'FriendlyMovingNPC11_5':(313,2600),
 'FriendlyMovingNPC2_2':(-132,995),'FriendlyMovingNPC6':(139,1150),
 'FriendlyMovingNPC3':(-1088,1946),'FriendlyMovingNPC4':(2393,1670),
 'FriendlyMovingNPC5':(-2026,-265),'FriendlyMovingNPC7_5':(-1780,53),
 'FriendlyMovingNPC8_8':(2927,1215),'FriendlyMovingNPC9_11':(3397,1131),
 'FriendlyMovingNPC_2':(3036,-308)}
for k,xy in starts.items():
 assert nm(ep(actors[k],'PatrolPath')) in paths
 place(k,*xy,51)
log('walking routes',len(paths),len(starts))
# Rebase each scene once, including the shots filmed on a second set.
def shift(name,key):
 x,y,z=source[key][2]
 if z>29000 or key in ('LightSource_1','BP_GoodSky_2','ExponentialHeightFog_1'):return (0,0,0)
 if name=='CorydonDuesIntro':return (-22210,9050,543) if key=='CineCameraActor_13' else (0,0,0)
 if name in ('TheresaDesertRose','TheresaSayNO','SayYestoTheresa'):return (-15400,8545,343)
 if name=='Theresa':return (-23029,11110,343)
 if name in ('CraftTutorial','CraftTutorial2'):return (-19634,9821,343)
 if name=='DealtWithBAndits':return (-22218,7675,343)
 if name=='DroneMalf':return (-24343,3223,345)
 if name=='Augustusmetbycamppeople' and key!='P_Snow2_2':
  return (-23365,4220,343) if x>20100 else (-16770,6890,343)
 if name.startswith('Augustus') or key=='P_Snow2_2':return (-15393,6070,343)
 return (0,0,0)
for path,lst in data.items():
 for label,keys in lst:
  for k in keys or []:
   diff=shift(path.split('/')[-1],k)
   if k not in places and k not in kept and any(diff):places[k]=tuple(x+y for x,y in zip(source[k][2],diff))
for k in ['LightSource_1','BP_GoodSky_2','ExponentialHeightFog_1']:
 if k in actors:off(actors[k]);kept.add(k)
def rebase(k,x,y,z):
 p,q,r=source[k][2]
 places[k]=(p+x,q+y,r+z)
for k,v in source.items():
 if k not in actors or k in kept or k in places:continue
 x,y,z=v[2]
 if v[1]=='LevelSequenceActor' or k in bindings or z>29000 or (3500<z<6200 and abs(x)<4500):kept.add(k)
 if v[1] in ('BP_Camera_C','BP_EnemySpawnLocation_C','BP_PlayerSpawnLocation_C','BP_PlayerUnitForwardLocation_C','BP_InteractionBattle_C','BP_BattleController_C'):kept.add(k)
 if k=='EnemyNPC2_2':place(k,-3181,1240,46)
 if k=='EnemyNPC1_4':kept.add(k)
 if v[1]=='TriggerVolume' and k in refs and z<10000:
  # Original paired inside/outside thresholds continue to run their quest events.
  near=[(14950,-6080,0),(18055,-7703,9),(18951,-6141,2),(21689,-8210,4),(23176,-6930,7),(21060,-6134,6),(17027,-5238,3),(23456,-4143,5),(22568,-9320,10),(22147,-5287,8),(26596,-10893,11)]
  X,Y,i=min(near,key=lambda q:(q[0]-x)**2+(q[1]-y)**2)
  if abs(X-x)<100 and abs(Y-y)<145:
   tx,ty=tents[i][:2]
   place(k,tx,ty+(82 if y>Y else -80),89)
  elif k in ('TriggerVolume16','TriggerVolume18','TriggerVolume19'):
   place(k,-1440,{'TriggerVolume16':-1238,'TriggerVolume18':-1383,'TriggerVolume19':-1076}[k],89)
  elif k=='TriggerVolume13':place(k,-2540,-1095,89)
for k,p in places.items():
 a=actors[k]
 if a.get_attach_parent_actor() is None:at(a,*p)
 if nm(a.get_class()).endswith('_C') and any(abs(p[0]-x)<221 and y-435<p[1]<y for x,y,*_ in tents):
  tags(a,'RB_Detail')
 kept.add(k)
# Preserve the purpose-built offstage battle platform and full upper/lower priest set.
for k,v in source.items():
 if v[1]=='StaticMeshActor' and 14800<v[2][0]<16400 and -7510<v[2][1]<-6880:kept.add(k)
 if v[2][2]>29776 and 18800<v[2][0]<21500 and v[1] in ('StaticMeshActor','PaperSpriteActor','PaperFlipbookActor','PointLight','SpotLight'):tags(actors[k],'RB_Loft')
log('translated',len(places),len(kept))
loot=('BP_Chest_C','BP_ChestLocked_C','BP_RandomFind_C','BP_LootContainerJar_C')
for k,a in actors.items():
 if not u.SystemLibrary.is_valid(a):continue
 cls=nm(a.get_class())
 if cls in loot:kill(a);continue
 if k in kept or k not in source or cls in ('BP_InteractionDetector_C','RecastNavMesh','GroupActor','WorldSettings','Brush','LightmassImportanceVolume') or a.get_attach_parent_actor():continue
 if k in refs:
  off(a)
  continue
 if cls in ('Landscape','LandscapeGizmoActiveActor'):
  off(a)
  continue
 kill(a)
log('trimmed',len(E.get_all_level_actors()))
runpy.run_path(str(A/'Outskirts.py'))['audit'](world)
# New assets stay in the existing CampOverlook package. Never write to the shared original sequences.
aliases={key:nm(actors[key]) for key in bindings if nm(actors[key])!=key}
for k in ('BP_RandomFind2','BP_RandomFind_2'):
 a=next(a for a in court if a.actor_has_tag('Legacy_'+k))
 at(a,*source[k][2])
 tags(a,'RB_Loft')
 if k in bindings:aliases[k]=nm(a)
log('actor aliases',aliases)
put('SceneAliases',aliases)
put('LifeRaw',cast(world))
tools=u.AssetToolsHelpers.get_asset_tools()
shots={}
links=[]
for path,lst in data.items():
 name=path.split('/')[-1]
 target=dst+'/LS_RC2_'+name
 assert not L.does_asset_exist(target),target
 s=tools.duplicate_asset('LS_RC2_'+name,dst,L.load_asset(path))
 assert s and s.get_path_name().startswith(dst+'/LS_RC2_'),name
 shots[name]=s
 assert len(s.get_bindings())==len(lst)
 for i,(label,ids) in enumerate(lst):
  if ids:links.append(' '.join(['seq',s.get_path_name(),str(i)]+[aliases.get(k,k) for k in ids]))
(D/'Game/Saved/CampLayout.txt').write_text('\n'.join(links))
u.SystemLibrary.execute_console_command(world,'Camp.Layout apply')
edited=0
for path,lst in data.items():
 name=path.split('/')[-1]
 s=shots[name]
 for group,(label,ids) in zip(s.get_bindings(),lst):
  if not ids:continue
  objs=[nm(x) for x in s.locate_bound_objects(group,world)]
  assert objs==[aliases.get(k,k) for k in ids],(name,label,ids,objs)
  delta=shift(name,ids[0])
  if not any(delta):continue
  for tr in group.get_tracks():
   if '3DTransform' not in nm(tr.get_class()):continue
   for part in tr.get_sections():
    if 'Additive' in str(ep(part,'blend_type')):continue
    for ch,val in zip(list(part.get_channels())[:3],delta):
     if ch.has_default():ch.set_default(ch.get_default()+val)
     for frame in ch.get_keys():frame.set_value(frame.get_value()+val);edited+=1
 for tr in s.get_master_tracks():
  for section in tr.get_sections():
   if hasattr(section,'get_sequence') and nm(section.get_sequence()) in shots:section.set_sequence(shots[nm(section.get_sequence())])
 assert L.save_loaded_asset(s,False),name
for a in E.get_all_level_actors():
 if isinstance(a,u.LevelSequenceActor):
  a.modify()
  a.set_sequence(shots[nm(a.get_sequence())])
log('rebased sequence keys',edited)
u.SystemLibrary.execute_console_command(world,'Camp.Restore retarget')
aa={nm(a):a for a in E.get_all_level_actors()}
# Cinematic blocking should never eject a pawn from the ground.
for name in {v for lst in data.values() for label,keys in lst if keys for v in keys}:
 a=aa.get(name)
 if not a or a.get_actor_location().z>29000:continue
 if nm(a.get_class()) in ('StaticMeshActor','PaperSpriteActor','PaperFlipbookActor','SequenceCharacter_C','Emitter','NiagaraActor') or 'SequenceActor' in nm(a.get_class()):
  a.modify()
  a.set_actor_enable_collision(False)
  for component in a.get_components_by_class(u.PrimitiveComponent):
   component.set_collision_profile_name('NoCollision')
# Keep the smithy clear of the awning, and place the canopies along the south route.
for k in ['Court_RCShade_366','Court_RCStores_367','Court_RCBarrel_368','Court_RCBarrel_369']:
 a=aa[k]
 x,y,z=vec(a.get_actor_location())
 at(a,x+925,y+1279,z)
for k,x,y in [('RediitMan1_2',417,-355),('HunterInTent_2',1657,2667),('RediitWoman6_2',2040,2185),('RediitWoman3_2',1811,-1935)]:
 a=aa[k]
 at(a,x,y,a.get_actor_location().z)
# A few family belongings, keeping the thresholds and paths clear.
for i,(x,y) in enumerate([(-443,-10),(522,-170),(-630,1050),(660,1110),(-1340,2900),(-520,2810),(1020,2980),(1570,2860),(-2710,520),(-2360,2330),(2130,2400),(3080,3670),(-1440,-1160),(-2540,-1410),(1465,1240)]):
 width=200 if i in (0,4,6,9,11,12,13,14) else 143
 if i not in (1,3,13):
  a=add('Stores',x+(-1 if i%2==1 else 1)*(width-24),y-70,1,False,'Sacks %02d'%(i+1))
  a.set_actor_scale3d(V(.65,.65,.68))
  tags(a,'RB_Detail')
 if i in (8,9,10,11):
  a=add('Stores',x+width+47,y+29,0,False,'Door baskets %02d'%i)
  a.set_actor_scale3d(V(.84,.84,.88))
# The secretary's desk is off the stair and the principal conversation marks.
add('Ledger',20430,-9148,29668,False,'Visitors register')
for x,y in [(2710,-1176),(3468,-1283),(3266,-1106),(3573,-967),(2090,300),(2740,488)]:
 a=add('Stores',x,y,0,False,'Camp stores')
 a.set_actor_scale3d(V(.75,.75,.82))
log('solid ground')

# Keep the lane free of the packing props that preceded the households.
for actor,x,y in [
 ('Court_RCOreCart_384',1962,210),('Court_RCOreCart_386',3549,3702),
 ('Court_RCRail_378',3620,915),('Court_RCT_HeremusFoliage1_Mesh_477',-2768,1970),
 ('Court_RCT_HeremusFoliage2_Mesh2_478',-2711,1992),('Court_RCT_HeremusFoliage1_Mesh_479',-2682,1993)]:
 a=aa[actor]
 at(a,x,y,a.get_actor_location().z)
for a in aa.values():
 if a.actor_has_tag('RC_Threshold') and nm(a)!='TriggerVolume38':
  a.modify()
  a.set_actor_enable_collision(False)

# The dropship set sits 43 m above the courtyard. Its imported Wall UCX
# extends through the playable level. It is scenery for the intro only.
for a in aa.values():
 p=a.get_actor_location()
 if 3500<p.z<6200 and abs(p.x)<4500 and isinstance(a,u.StaticMeshActor):
  a.modify()
  a.set_actor_enable_collision(False)
  a.static_mesh_component.set_collision_profile_name('NoCollision')
assert not aa['Wall_2'].get_actor_enable_collision()
log('stage collision fixed')

assert E.save_current_level()
put('LifeResult',cast(world))
log('LIFE SAVED')

