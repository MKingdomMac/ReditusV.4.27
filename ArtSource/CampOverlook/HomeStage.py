"""Apply once to a fresh copy of the current RediitCampV2. Never save legacy maps."""
from pathlib import Path
import unreal as u,json,runpy,ast,re
D=Path('E:/ReditusBuilds/Observatory')
A=Path(__file__).resolve().parent
assert Path(u.SystemLibrary.get_project_directory()).resolve()==D/'Game'
kit=runpy.run_path(str(A/'Import.py'))
grid=runpy.run_path(str(A/'Grid.py'))
E,L=u.EditorLevelLibrary,u.EditorAssetLibrary
V,R=u.Vector,u.Rotator
nm,edit,log=grid['nm'],grid['setp'],grid['log']
root='/Game/CampOverlook/'
art=root+'Art/'
def load(path):
 a=L.load_asset(path);assert a,path
 return a
def tags(a,*more):
 a.modify();edit(a,tags=list(dict.fromkeys([str(x) for x in a.get_editor_property('tags')]+list(more))))
def place(a,x,y,z):
 a.modify()
 a.set_actor_location(V(x,y,z),False,True)
def spawn(cls,x,y,z,label):
 return grid['spawn'](world,cls,x,y,z,label,'Residents')
def sprite(a,book):
 p=a.get_component_by_class(u.PaperFlipbookComponent)
 a.modify();p.modify();p.set_mobility(u.ComponentMobility.MOVABLE)
 p.set_flipbook(load(book));p.stop();p.set_playback_position_in_frames(0,False)
 p.set_material(0,load('/Paper2D/MaskedLitSpriteMaterial'))
 p.set_collision_profile_name('NoCollision')
 a.set_actor_enable_collision(False)
 return p
def remove_leans():
 # Take out only our additive acting sections. The authored paths, cuts,
 # ZD animation tracks, event tracks and full-shot blocking all remain.
 stage=None;total=0; removed=0;keepers=0
 for line in (A/'Performances.py').read_text(encoding='utf-8-sig').splitlines():
  if line.startswith("scene('"):stage=line.split("'")[1]
  if not line.startswith("beat("):continue
  args=[ast.literal_eval(i) for i in ast.parse(line).body[0].value.args]
  seq=scenes[stage]
  idx,label=args[:2]
  groups=list(seq.get_bindings());b=groups[idx]
  assert str(b.get_display_name())==label
  if 'drone' in label.lower() or 'airloft' in label.lower():keepers+=1;continue
  candidates=[b]+[j for j in groups if j.get_parent().is_valid() and str(j.get_parent().get_display_name())==label]
  found=[]
  for cb in candidates:
   for t in cb.get_tracks():
    if not isinstance(t,u.MovieScene3DTransformTrack):continue
    for s in t.get_sections():
     if not s.has_start_frame() or s.get_start_frame()!=args[2][0] or s.get_end_frame()!=args[-1][0]+1:continue
     keys=list(s.get_channels()[0].get_keys())
     if len(keys)==len(args)-2 and all(k.get_time().frame_number.value==p[0] and abs(k.get_value()-(p[1:] or [0])[0])<.01 for k,p in zip(keys,args[2:])):
      found.append((cb,t,s))
  total+=1
  if not found:
   log('missing',stage,idx,label,args[2][0],[(str(child.get_display_name()),s.get_start_frame(),s.get_end_frame(),len(s.get_channels()[0].get_keys())) for child in groups for t in child.get_tracks() if isinstance(t,u.MovieScene3DTransformTrack) for s in t.get_sections() if s.has_start_frame() and s.get_start_frame()==args[2][0]])
   continue
  assert len(found)==1,(stage,idx,label,len(found))
  cb,t,s=found[0];seq.modify();t.modify()
  t.remove_section(s)
  if not list(t.get_sections()):cb.remove_track(t)
  dirty.add(stage);removed+=1
 assert removed in (0,total),(total,removed)
 log('Removed human offsets',removed,'of',total,'drone actions retained',keepers)
def position(n,x,y,z=None,walk=False):
 b=groups[n]
 a,=seq.locate_bound_objects(b,world)
 p=a.get_actor_location()
 t,=[t for t in b.get_tracks() if isinstance(t,u.MovieScene3DTransformTrack)]
 s,=t.get_sections();s.modify()
 for j,v in enumerate([x,y,z]):
  if v is None:continue
  c=s.get_channels()[j]
  kk=list(c.get_keys())
  vals=v if isinstance(v,list) else [v]*len(kk)
  assert len(vals)==len(kk) and len(kk)>0,(n,j,len(kk),vals)
  shift=0 if walk else p.to_tuple()[j]
  c.set_default(float(vals[0]-shift))
  for k,y1 in zip(kk,vals):k.set_value(float(y1-shift))
def visibility(index,default,changes=[]):
 b=groups[index];t,=[t for t in b.get_tracks() if isinstance(t,u.MovieSceneVisibilityTrack)]
 s,=t.get_sections();s.modify();c=s.get_channels()[0]
 for k in list(c.get_keys()):c.remove_key(k)
 c.set_default(default)
 for f,v in [(0,default)]+changes:c.add_key(u.FrameNumber(f),v)
def stage(name):
 global seq,groups
 seq=scenes[name];seq.modify();groups=list(seq.get_bindings());dirty.add(name)
def setup():
 global aa,world,scenes,dirty
 kit['import_kit']('HomeGeometry.json',True)
 room=load(art+'SM_RC2_RoomAugustus')
 room.set_material(0,load(art+'M_RC2_Town'));kit['save'](room)
 assert E.load_level('/Game/maps/RediitCampV2')
 world=E.get_editor_world()
 aa={nm(a):a for a in E.get_all_level_actors()}
 assert not any(a.actor_has_tag('RC_EmptyTable') for a in aa.values())
 scenes={k:load(root+'LS_RC2_'+k) for k in json.loads((D/'PerformanceKeys.json').read_text())}
 dirty=set()
 remove_leans()
 tagged=set()
 for name,shot in scenes.items():
  for b in shot.get_bindings():
   if not b.get_parent().is_valid():
    for a in shot.locate_bound_objects(b,world):
     if not isinstance(a,u.PaperFlipbookActor) or a.get_name() in tagged:continue
     key=nm(a)
     if not re.search('august|ceaser|caeser|caesr|theresa|cult|leader|oldlady|redii|wife',key,re.I):continue
     if key in ['Ceaserbackidleidle3_2','AugustWifeRightIdle_11']:continue
     tags(a,'RC_StillCast')
     p=a.get_component_by_class(u.PaperFlipbookComponent)
     if p.get_flipbook() and re.search('^(Augustus|Ceaser|Theresa|CultWoman)(Front|Right|Left|Back)([0-9_]|$)',nm(p.get_flipbook()),re.I):tags(a,'RC_Travel')
     tagged.add(key)
 log('Checked sequences',len(scenes),'human flipbook actors',len(tagged))
 # The cot on the west side ends at -1486, the desk at y=2533.
 stage('Theresa')
 for i in (10,11,12,13,15):visibility(i,False)
 visibility(14,True,[(31,False)])
 visibility(16,False,[(31,True)])
 position(14,-1412,2654,38);position(6,-1336,2778,39)
 position(9,-1336,[2778,2654],39,True)
 position(7,-1196,2658,39)
 position(16,-1374,2654,41)
 place(aa['Theresa2_2'],-1412,2654,44)
 place(aa['TheresasFather_2'],-1341,2542,44)
 place(aa['RediitOldWoman1_2'],-1246,2774,44)
 obj=aa['Ceaserbackidleidle3_2']
 sprite(obj,art+'F_RC2_Dandelion');tags(obj,'RC_Profiles')
 sprite(aa['AugustusBackIdle2_2'],art+'F_RC2_AugustusCounsel')
 tags(aa['AugustusBackIdle2_2'],'RC_Counsel')
 log('Theresa restaged')
 stage('AugustusDarkRoot')
 for i in (4,5,7,8,9,10,11):visibility(i,False)
 position(6,-439,-343,52)
 position(12,[-362,-443],[-329,-90],None,True)
 w=aa['AugustWifeRightIdle_11']
 sprite(w,art+'F_RC2_Porridge');tags(w,'RC_Dining','RB_Detail')
 # Existing actor keeps all its visibility bindings. It uses the grounded front cel.
 air=aa['DroneIdle_39']
 place(air,-598,-397,80)
 sprite(air,'/Game/Flipbooks/OverworldPlayerCharacterFlipbooks/Drone/IdleDrone2')
 air.set_actor_hidden_in_game(True)
 edit(air,hidden=True)
 tags(air,'RB_Detail','RC_BenchDrone','RC_CinematicOnly')
 book=spawn(u.PaperSpriteActor,-439,-343,52,'Family dinner table')
 comp=book.get_component_by_class(u.PaperSpriteComponent)
 comp.set_mobility(u.ComponentMobility.MOVABLE);comp.set_sprite(load(art+'S_RC2_Porridge_00'))
 comp.set_material(0,load('/Paper2D/MaskedLitSpriteMaterial'));comp.set_collision_profile_name('NoCollision')
 tags(book,'RB_Detail','RC_EmptyTable');book.set_actor_enable_collision(False)
 a=aa['RCInterior01Loom'];a.modify();mc=a.static_mesh_component;mc.modify()
 edit(mc,static_mesh=room,override_materials=[])
 assert mc.get_editor_property('static_mesh')==room
 log('Dinner and beds ready',str(len(dirty)))
 for name in sorted(dirty):
  assert L.save_loaded_asset(scenes[name],False),name
 assert E.save_current_level()
 log('Home saved',len(dirty))
if __name__=='__main__':setup()

