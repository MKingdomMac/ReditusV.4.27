"""Wire the V1 training interaction to the same V2 camp battle actor as His Hissness."""
import unreal as u,runpy
from pathlib import Path
here=Path(__file__).resolve().parent
ns=runpy.run_path(str(here/'HomeStage.py'))
L,E,V,R,log,place=[ns[k] for k in ['L','E','V','R','log','place']]
H=u.SpiderLab
D=ns['D']
def door_flight():
 # These two are absolute world-space tracks. Preserve the landing, event
 # section, key times, dialogue and the later camera cuts.
 s=L.load_asset('/Game/CampOverlook/LS_RC2_Augustusmetbycamppeople')
 s.modify()
 def path(index,keys):
  b=list(s.get_bindings())[index]
  track,=[t for t in b.get_tracks() if isinstance(t,u.MovieScene3DTransformTrack)]
  part=track.get_sections()[0];part.modify()
  for j,c in enumerate(list(part.get_channels())[:6]):
   for k in c.get_keys():
    f=k.get_time().frame_number.value
    if f in keys and j<len(keys[f]):k.set_value(float(keys[f][j]))
   start=min(keys)
   if j<len(keys[start]):c.set_default(float(keys[start][j]))
 path(21,{100:(-443,21,68),136:(-430,137,137),137:(-429,140,140),
          195:(-296,213,352),196:(-292,215,356),225:(-173,263,443),
          226:(-169,265,444),256:(-42,386,362),257:(-39,391,359),
          294:(10,545,189),315:(10,775,111)})
 path(19,{100:(-425,813,228,0,-11,-91),136:(-420,924,290,0,-11,-91),
          137:(-419,927,293,0,-11,-91),195:(-286,1001,431,0,-5,-91),
          196:(-282,1003,434,0,-5,-91),225:(-166,1053,476,0,-2,-91),
          226:(-162,1055,477,0,-2,-91),257:(-30,1172,405,0,-3,-91),
          295:(22,1322,226,0,-3,-91),315:(23,1518,136,0,-2,-91)})
 # The crowd waits on frame 99. The next camera owns the flight. Do not
 # park a second visible drone in the doorway or the street before that cut.
 def reveal(index,first,last=None):
  b=list(s.get_bindings())[index]
  track,=[t for t in b.get_tracks() if isinstance(t,u.MovieSceneVisibilityTrack)]
  sec,=track.get_sections();sec.modify()
  c=sec.get_channels()[0]
  for k in list(c.get_keys()):c.remove_key(k)
  c.set_default(False)
  for f,v in [(0,False)]+([(first,True)] if first is not None else [])+([(last,False)] if last else []):
   c.add_key(u.FrameNumber(f),v)
 reveal(21,100,564)
 # The old sequence characters have no PaperFlipbook at runtime in V2.
 # Keep the original bindings intact but hide the empty stand-ins.
 for n in (31,32):reveal(n,None)
 reveal(35,564)
 path(35,{468:(-2095,-1380,119),650:(-2095,-1190,74)})
 world=E.get_editor_world()
 actors=list(E.get_all_level_actors())
 hero='/Game/Flipbooks/OverworldPlayerCharacterFlipbooks/'
 for name,book,x in [('Augustus','Augustus/right/AugustusRightIdle',-2204),
                     ('Caesar','Ceaser/Left/ceaserleftidle',-1986)]:
  tag='RC_RepairLane'+name
  a=next((a for a in actors if a.actor_has_tag(tag)),None)
  if not a:
   a=ns['grid']['spawn'](world,u.PaperFlipbookActor,x,-1108,38,name+' with Airloft','Story')
   ns['tags'](a,tag,'RC_StillCast')
  ns['sprite'](a,hero+book)
  ns['edit'](a,hidden=True)
  a.set_actor_hidden_in_game(True)
  place(a,x,-1108,38)
  binding=next((b for b in s.get_bindings() if not b.get_parent().is_valid() and a in s.locate_bound_objects(b,world)),None)
  if not binding:
   binding=s.add_possessable(a)
   vis=binding.add_track(u.MovieSceneVisibilityTrack).add_section()
   vis.set_range(s.get_playback_start(),s.get_playback_end())
   vis.set_completion_mode(u.MovieSceneCompletionMode.RESTORE_STATE)
   c=vis.get_channels()[0]
   c.set_default(False)
   c.add_key(u.FrameNumber(0),False)
   c.add_key(u.FrameNumber(564),True)
  assert a in s.locate_bound_objects(binding,world)
 # Frame the three faces above the dialogue panel, clear of the lane's NPCs.
 cam=list(s.get_bindings())[29]
 tracks=[t for t in cam.get_tracks() if isinstance(t,u.MovieScene3DTransformTrack)]
 target=(-2095,-456,288,0,-17,-90)
 if not tracks:
  tr=cam.add_track(u.MovieScene3DTransformTrack).add_section()
  tr.set_range(564,s.get_playback_end())
  tr.set_completion_mode(u.MovieSceneCompletionMode.RESTORE_STATE)
  for j,c in enumerate(list(tr.get_channels())[:9]):c.set_default(float((target+(1,1,1))[j]))
 else:
  for tr in tracks[0].get_sections():
   tr.modify()
   for j,c in enumerate(list(tr.get_channels())[:6]):
    c.set_default(float(target[j]))
    for k in c.get_keys():k.set_value(float(target[j]))
 assert L.save_loaded_asset(s,False)
 log('Flight from the house and repair lane')

def baked_materials(names,verify=False):
 # The editor can infer this flag on first load. Persist it for cooked games.
 for name in names:
  assert name.startswith('M_RC2_') and name.isidentifier()
  mat=ns['load']('/Game/CampOverlook/Art/'+name)
  if not verify:
   mat.modify()
   if not mat.get_editor_property('used_with_static_lighting'):
    ns['edit'](mat,used_with_static_lighting=True)
   assert L.save_loaded_asset(mat,False),name
  assert mat.get_editor_property('used_with_static_lighting'),name
 log('Baked camp materials',len(names))

def room_lightmaps(verify=False):
 # Room atlases intentionally overlap UV0. Repack independent islands on
 # channel 1 for the static lamps without touching the pixel artwork.
 S=u.EditorStaticMeshLibrary
 meshes={a.static_mesh_component.static_mesh for a in E.get_all_level_actors() if a.actor_has_tag('RC_Interior')}
 for mesh in meshes:
  if not verify:
   mesh.modify()
   build=S.get_lod_build_settings(mesh,0)
   ns['edit'](build,generate_lightmap_u_vs=True,src_lightmap_index=0,dst_lightmap_index=1,min_lightmap_resolution=128)
   S.set_lod_build_settings(mesh,0,build)
   ns['edit'](mesh,light_map_coordinate_index=1,light_map_resolution=128)
   assert L.save_loaded_asset(mesh,False)
  assert mesh.get_editor_property('light_map_coordinate_index')==1
  # UE4's get_num_uv_channels counts imported channels. The lightmap
  # channel is generated in render data when the static mesh builds.
  b=S.get_lod_build_settings(mesh,0)
  assert b.get_editor_property('generate_lightmap_u_vs') and b.get_editor_property('dst_lightmap_index')==1
 log('Indoor lightmap UVs',len(meshes))

def daylight(verify=False):
 # A camera at 800 cm sees clear foreground sprites. The distant trees
 # and stone terraces recede into dust beyond the near conversation plane.
 all_actors=E.get_all_level_actors()
 fogs=[a for a in all_actors if isinstance(a,u.ExponentialHeightFog) and not a.actor_has_tag('RC_Retired')]
 assert len(fogs)<=1
 if not fogs:
  assert not verify
  fog=u.SilkBuilder.place(E.get_editor_world(),u.ExponentialHeightFog,V(0,0,85),R())
  fog.set_actor_label('RC | Distant dust');fog.set_folder_path('Overlook/Light')
 else:fog=fogs[0]
 c=fog.get_component_by_class(u.ExponentialHeightFogComponent)
 if not verify:
  fog.modify();c.modify()
  fog.set_actor_hidden_in_game(False)
  fog.set_actor_location(V(0,0,85),False,True)
  c.set_visibility(True)
  ns['edit'](c,fog_density=.017,fog_height_falloff=.22,fog_max_opacity=.32,
             fog_inscattering_color=u.LinearColor(.45,.365,.27,1.),start_distance=1150.,
             directional_inscattering_color=u.LinearColor(.15,.09,.045,1.),
             directional_inscattering_start_distance=1570.,enable_volumetric_fog=False)
 assert abs(c.get_editor_property('start_distance')-1150.)<.1
 log('Fog',fog.get_name(),fog.get_actor_location(),c.get_editor_property('fog_density'))
 # Keep the oblique key and shadow direction. A small lift on the
 # existing front fill preserves sprite colour under the awnings.
 levels={'Court_RCRakinglight0_0':3.57,'Court_RCRakinglight1_1':2.05}
 for a in all_actors:
  if a.get_name() not in levels:continue
  lc=a.get_component_by_class(u.DirectionalLightComponent)
  n=levels.pop(a.get_name())
  if not verify:
   a.modify();lc.modify()
   ns['edit'](lc,intensity=n)
  log('Camp daylight',a.get_name(),lc.get_editor_property('intensity'),a.get_actor_rotation())
  assert abs(lc.get_editor_property('intensity')-n)<.01
 assert not levels,levels

def room_extent(a):
 name=a.static_mesh_component.static_mesh.get_name().replace('SM_RC2_Room','')
 if name in ('Drones','Widow'):return 272,336
 if name=='Cistern':return 234,257
 if name.startswith('Long') or name=='Augustus':return 222,435
 if name.startswith('Row'):return 170,316
 raise AssertionError(name)

def sprite_lighting(verify=False):
 """Keep direct sprite lighting independent of both the static bake and the key shadows."""
 world=E.get_editor_world()
 assert world.get_name()=='RediitCampV2'
 actors=E.get_all_level_actors()
 # Channel 1 is already in use by the flashback set. Reserve channel 2
 # for the cast so the room lights never brighten the environment.
 receivers=0
 for a in actors:
  if verify:
   for component in a.get_components_by_class(u.PrimitiveComponent):
    if not component.get_editor_property('lighting_channels').channel2:continue
    assert isinstance(component,u.PaperFlipbookComponent),component.get_path_name()
    material=component.get_material(0)
    assert material and material.get_name()=='MaskedLitSpriteMaterial',component.get_path_name()
   if not a.actor_has_tag('RC_SpriteLight'):
    for component in a.get_components_by_class(u.LightComponent):
     assert not component.get_editor_property('lighting_channels').channel2,component.get_path_name()
  if a.actor_has_tag('RC_Retired'):continue
  if a.get_class().get_name().startswith(('BP_Chest','Bp_Door','Candles','ComupterTerminal','Generator')):continue
  for p in a.get_components_by_class(u.PaperFlipbookComponent):
   m=p.get_material(0)
   if not m or m.get_name()!='MaskedLitSpriteMaterial':continue
   channels=p.get_editor_property('lighting_channels')
   if not channels.channel0:continue
   if not verify and not channels.channel2:
    a.modify();p.modify()
    p.set_lighting_channels(True,channels.channel1,True)
   assert p.get_editor_property('lighting_channels').channel2,p.get_path_name()
   receivers+=1
 assert receivers>100,receivers
 fills=[a for a in actors if a.actor_has_tag('RC_SpriteLight')]
 placed={a.get_actor_label():a for a in fills}
 assert len(fills)==len(placed)
 def light(label,kind,point,intensity,tint,radius=None):
  label='RC | '+label
  a=placed.pop(label,None)
  if not a:
   assert not verify,label
   a=u.SilkBuilder.place(world,kind,point,R())
   a.set_actor_label(label);a.set_folder_path('Overlook/Light/Sprites')
   ns['tags'](a,'RC_SpriteLight')
  assert isinstance(a,kind)
  c=a.get_component_by_class(u.LightComponent)
  if not verify:
   a.modify();c.modify()
   c.set_mobility(u.ComponentMobility.MOVABLE)
   a.set_actor_location(point,False,True)
   c.set_lighting_channels(False,False,True)
   ns['edit'](c,intensity=intensity,light_color=u.Color(*tint,255),cast_shadows=False,
              specular_scale=0.,affect_translucent_lighting=False,
              volumetric_scattering_intensity=0.,indirect_lighting_intensity=0.)
   if radius is not None:
    ns['edit'](c,use_inverse_squared_falloff=False,light_falloff_exponent=2.,
               attenuation_radius=radius,max_draw_distance=1950.,max_distance_fade_range=360.)
   else:a.set_actor_rotation(R(0,-14,-92),True)
  channels=c.get_editor_property('lighting_channels')
  assert not channels.channel0 and not channels.channel1 and channels.channel2,label
  assert c.get_editor_property('mobility')==u.ComponentMobility.MOVABLE and not c.get_editor_property('cast_shadows')
  assert abs(c.get_editor_property('intensity')-intensity)<.01
  assert (a.get_actor_location()-point).length()<.1,label
  if radius is not None:assert abs(c.get_editor_property('attenuation_radius')-radius)<.1
 # A small skylight contribution on the front of shaded sprites.
 light('Sprite sky fill',u.DirectionalLight,V(0,210,640),.42,(218,235,255))
 # The rear wall sconces are behind the sprite normals. Put their reflected
 # light on the room side of the threshold, so a moving sprite receives a
 # warm gradient from the doorway to the rear work surface.
 rooms=[a for a in actors if a.actor_has_tag('RC_Interior')]
 assert len(rooms)==15
 for room in rooms:
  w,d=room_extent(room)
  local=V(-w*.09,-d*.19,134)
  pose=room.get_actor_transform()
  pos=pose.transform_location(local) if hasattr(pose,'transform_location') else u.MathLibrary.transform_location(pose,local)
  light('Sprite bounce '+room.get_name(),u.PointLight,pos,2.55,(255,228,196),d*.97+86.)
 assert not placed,placed
 log('Sprite lighting',receivers,'receivers',len(rooms),'point lights and one soft fill')

def stage_lighting(verify=False):
 """Update just the placed Camp V2 cast and lamp jars. Repeatable on saved maps."""
 world=E.get_editor_world()
 actors=list(E.get_all_level_actors())
 lit=ns['load']('/Paper2D/MaskedLitSpriteMaterial')
 wall=ns['load']('/Game/CampOverlook/Art/M_RC2_Dwellings')
 seqs=[L.load_asset(str(p).split('.')[0]) for p in L.list_assets('/Game/CampOverlook',False)
       if str(p).split('/')[-1].startswith('LS_RC2_')]
 cast={}
 for seq in seqs:
  for b in seq.get_bindings():
   if b.get_parent().is_valid():continue
   for actor in seq.locate_bound_objects(b,world):
    if not isinstance(actor,u.Actor) or 'Balloon' in actor.get_name():continue
    for comp in actor.get_components_by_class(u.PaperFlipbookComponent):
     cast[comp.get_path_name()]=comp
 for a in actors:
  if a.actor_has_tag('RC_CatCast') or a.actor_has_tag('RC_HouseCat') or a.actor_has_tag('RC_StillCast'):
   for p in a.get_components_by_class(u.PaperFlipbookComponent):cast[p.get_path_name()]=p
 for name,c in cast.items():
  if not verify and c.get_material(0)!=lit:
   c.get_owner().modify();c.modify();c.set_material(0,lit)
  assert c.get_material(0)==lit,name
 log('MaskedLitSpriteMaterial',len(cast),'components across',len(seqs),'sequences')
 assert len(cast)>40
 # Lamp coordinates are measured on the rear wall in Town.lua. The same
 # texel locations map to different positions for each room footprint.
 lamps={a.get_actor_label():a for a in actors if a.actor_has_tag('RC_RoomLight')}
 count=0
 for a in actors:
  if not a.actor_has_tag('RC_Interior'):continue
  c=a.static_mesh_component
  w,d=room_extent(a)
  if not verify:
   a.modify();c.modify();c.set_material(0,wall)
  assert c.get_material(0)==wall
  for side,x,y in [('L',73,51),('R',162,53)]:
   label='RC | Lamp '+a.get_name()+' '+side
   local=V(w*((x+.5)/122.-1),-d+24,198*(1.-(y+.5)/111.))
   pose=a.get_actor_transform()
   pos=pose.transform_location(local) if hasattr(pose,'transform_location') else u.MathLibrary.transform_location(pose,local)
   light=lamps.get(label)
   if not verify:
    if not light:
     light=u.SilkBuilder.place(world,u.PointLight,pos,R())
     light.set_actor_label(label);light.set_folder_path('Overlook/Homes')
     ns['tags'](light,'RC_RoomLight')
    light.modify()
    lc=light.get_component_by_class(u.PointLightComponent)
    lc.modify()
    lc.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_actor_location(pos,False,True)
    ns['edit'](lc,light_color=u.Color(255,191,122,255),intensity=140.,
               attenuation_radius=155.,cast_shadows=False)
    lc.set_mobility(u.ComponentMobility.STATIC)
   assert light and (light.get_actor_location()-pos).length()<.1,label
   lc=light.get_component_by_class(u.PointLightComponent)
   assert lc.get_editor_property('mobility')==u.ComponentMobility.STATIC
   count+=1
 log('Indoor lamp pairs',count//2)
 assert count==30
 if verify:assert len(lamps)==count

def chess_facing(actors):
 # The characters' Blueprint sets a directional idle at BeginPlay. Keep
 # the painted gestures when they face the chessboard again after talking.
 for side,field in [('Girl','EastFlipbook'),('Boy','West Flipbook')]:
  a=actors[side+'Child_2']
  f=ns['load'](ns['art']+'F_RC2_Chess'+side)
  a.modify()
  if side=='Boy':
   assert H.set_field(a,field,"PaperFlipbook'"+f.get_path_name()+"'")
   assert f.get_path_name() in H.value(a,field)
  p=a.get_component_by_class(u.PaperFlipbookComponent)
  p.modify();p.set_flipbook(f);p.set_looping(True);p.play_from_start()

def hold_walkers(actors):
 for key in ('CeaserSprint_11','CultManFront_5','CultManFront2_8','LeaderLeft_29',
             'LeaderFront_44','LeaderRight_47','LeaderBack_50','LeaderLeft2_53'):
  a=actors[key]
  assert a.actor_has_tag('RC_StillCast')
  if not a.actor_has_tag('RC_Travel'):
   a.modify()
   ns['tags'](a,'RC_Travel')

def goodbye(actors):
 # The selection pauses DesertRose at 297. Its two standing sprites belong to
 # that shot. Suppress them in each response so only that branch's cast shows.
 world=E.get_editor_world()
 for key in ('SayYestoTheresa','TheresaSayNO'):
  s=L.load_asset('/Game/CampOverlook/LS_RC2_'+key)
  s.modify()
  for who in ('CeaserRightIdle_28','Theresaleftidle2_22'):
   a=actors[who]
   if any(a in s.locate_bound_objects(b,world) for b in s.get_bindings()):continue
   b=s.add_possessable(a)
   track=b.add_track(u.MovieSceneVisibilityTrack)
   section=track.add_section()
   section.set_range(s.get_playback_start(),s.get_playback_end())
   section.set_completion_mode(u.MovieSceneCompletionMode.RESTORE_STATE)
   c=section.get_channels()[0]
   c.set_default(False)
   c.add_key(u.FrameNumber(0),False)
   assert a in s.locate_bound_objects(b,world)
  assert L.save_loaded_asset(s,False)
  log('Separated the response cast',key,len(s.get_bindings()))

def tower_pan(actors):
 # Reframe the tilt for the height of the new Great Tower. The neighbouring
 # flashback set occupies space above camp, visible only to other cameras.
 s=L.load_asset('/Game/CampOverlook/LS_RC2_CorydonDuesIntro')
 world=E.get_editor_world()
 b,=[b for b in s.get_bindings() if actors['CineCameraActor_13'] in s.locate_bound_objects(b,world)]
 t,=[t for t in b.get_tracks() if isinstance(t,u.MovieScene3DTransformTrack)]
 s.modify()
 sec=t.get_sections()[0]
 sec.modify()
 for j,value in [(0,1650.0),(2,None)]:
  c=sec.get_channels()[j]
  first,last=c.get_keys()
  assert first.get_time().frame_number.value in (1604,1755)
  if value is None:
   first.set_time(u.FrameNumber(1755));last.set_time(u.FrameNumber(2138))
   first.set_value(550.);last.set_value(1665.)
   c.set_default(550.)
  else:
   first.set_value(value);last.set_value(value);c.set_default(value)
 # Restrict the visibility overrides to the existing tower cut. Restore the
 # original visibility before the shot returns to the other set.
 ruins=[a for key,a in actors.items() if key.startswith('apocalypse_Building') and a.get_actor_location().z>3000 and isinstance(a,u.StaticMeshActor)]
 assert len(ruins)==6,len(ruins)
 for a in ruins:
  if any(a in s.locate_bound_objects(b,world) for b in s.get_bindings()): continue
  b=s.add_possessable(a)
  tr=b.add_track(u.MovieSceneVisibilityTrack)
  sec=tr.add_section()
  sec.set_range(1755,2142)
  sec.set_completion_mode(u.MovieSceneCompletionMode.RESTORE_STATE)
  c=sec.get_channels()[0]
  c.set_default(False)
  c.add_key(u.FrameNumber(1755),False)
  assert a in s.locate_bound_objects(b,world)
 assert L.save_loaded_asset(s,False)
 log('Tower camera revised',len(s.get_bindings()))

def move():
 assert E.load_level('/Game/maps/RediitCampV2')
 actors={a.get_name():a for a in E.get_all_level_actors()}
 dummy=actors['BP_TrainingDummy_2']
 host=actors['EnemyNPC2_2']
 director,=[a for a in actors.values() if isinstance(a,u.ReditusHouseChallenge)]
 arena=director.get_editor_property('arena')
 assert arena.get_class().get_name()=='BP_BattleSceneActor_C'
 assert arena.actor_has_tag('RC_HisHissness')
 battle=host.get_editor_property('battle')
 assert dummy.get_editor_property('dialogue').get_name()=='D_CaeserTraining'
 assert host.actor_has_tag('training') and (battle==arena or battle==actors.get('BP_InteractionBattle_2'))
 assert sum(1 for a in actors.values() if a.actor_has_tag('training'))==1
 assert 'BP_BattleDummy' in str(list(H.fields(host,True)))
 assert arena.get_editor_property('staticCamera') and arena.get_editor_property('PlayerForwardLocation')
 for field in ('enemySpawnLocations','playerSpawnLocations'):
  slots=list(arena.get_editor_property(field))
  assert len(slots)==4 and all(slots)
 if battle!=arena:
  # These four standalone markers were exclusive to the old one-slot scene.
  # The reusable scene supplies its own child actors, including a single lens.
  enemy,=battle.get_editor_property('enemySpawnLocations')
  hero,=battle.get_editor_property('playerSpawnLocations')
  owned=[battle.get_editor_property('staticCamera'),battle.get_editor_property('PlayerForwardLocation'),enemy,hero]
  assert {x.get_name() for x in owned}=={'BP_Camera_2','BP_PlayerUnitForwardLocation_2','BP_EnemySpawnLocation_2','BP_PlayerSpawnLocation_2'}
  host.modify()
  host.set_editor_property('battle',arena)
  assert host.get_editor_property('battle')==director.get_editor_property('arena')
  for obj in [battle]+owned:
   assert E.destroy_actor(obj)
 arena.modify()
 arena.set_actor_label('RC | Camp battle - Caesar training and His Hissness')
 place(dummy,-2850,742,46)
 log('Shared camp arena',arena.get_path_name(),host.get_editor_property('battle').get_path_name())
 place(actors['TheresasFather_2'],-1294,2538,44)
 hold_walkers(actors)
 goodbye(actors)
 door_flight()
 chess_facing(actors)
 room_lightmaps()
 stage_lighting()
 sprite_lighting()
 daylight()
 tower_pan(actors)
 assert E.save_current_level()
if __name__=='__main__':move()

