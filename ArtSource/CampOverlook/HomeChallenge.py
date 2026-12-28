"""Reditus camp story. Run in the isolated editor after HomeStage."""
from pathlib import Path
import unreal as u,runpy
A=Path(__file__).resolve().parent
ctx=runpy.run_path(str(A/'HomeStage.py'))
for key in ('V','R','E','L','load','art','root','edit','tags','log','grid','sprite'):
 globals()[key]=ctx[key]
tools=u.AssetToolsHelpers.get_asset_tools()
def asset(key,cls,factory):
 path=root+key
 if L.does_asset_exist(path):
  raise RuntimeError('Refusing to overwrite an existing camp story asset '+path)
 x=tools.create_asset(key,root.rstrip('/'),cls,factory())
 assert x,key
 return x
def write_lines(d,defeat=False):
 d.modify()
 def line(n,links,x,y,text='',who='',player=False,event=False):
  t={'Caesar':'DNT_CAESER','Augustus':'DNT_AUGUSTUS'}.get(who,'DNT_NONE')
  a=edit(u.DialogueNode(),id=n,links=links,coordinates=u.Vector2D(x,y),text=text,speaker_name=who,is_player=player,node_type=getattr(u.DialogueNodeType,t))
  if event:
   action=u.HouseChallengeEvent(outer=d)
   a.get_editor_property('events').append(action)
   log('Event count',len(a.get_editor_property('events')))
  return a
 data=[line(0,[1],0,-185)]
 if defeat:
  data+=[line(1,[2],0,0,'This cat rules our home. Who will save us from his might?','Caesar'),
         line(2,[],0,210,'Corydon Deus will give us magic, and we can remove this pest from our home.','Augustus')]
 else:
  # The links hold all progress. Leaving on a peaceful branch starts the next
  # conversation from the front, with no quest state or flags to reset.
  cat='His Hissness'
  data+=[line(1,[2,3],0,0,'Off my rug. Who rules this house?',cat),
         line(2,[4],-300,200,'Augustus built it. He does.',player=True),
         line(3,[5],300,200,'You do, Your Hissness.',player=True),
         line(4,[],-300,400,'Then Augustus can catch the mice. Good night.',cat),
         line(5,[6,7],300,400,'Quite. Now, who skimmed the cream off my yak milk?',cat),
         line(6,[8],0,610,'I did.',player=True),
         line(7,[9],600,610,'Airloft did.',player=True),
         line(8,[10,11],0,810,'I knew it. You can give me your bed, or you can fight me for it.',cat),
         line(9,[],600,810,'With what tongue?',cat),
         line(10,[12],-300,1020,'The bed is yours.',player=True),
         line(11,[13],300,1020,"I'll fight you for it.",player=True),
         line(12,[],-300,1220,'Good. That makes all three.',cat),
         line(13,[],300,1220,'Follow me outside. I just got this rug the way I like it.',cat,event=True)]
 edit(d,data=data,next_node_id=len(data))
 assert len(d.get_editor_property('data'))==len(data)
 assert L.save_loaded_asset(d,False)
 log('Branch',d.get_name(),len(data))
 return d
def lines(name,defeat=False):
 return write_lines(asset('D_RC2_'+name,u.Dialogue,u.DialogueFactory),defeat)

def replace_placeholder():
 # Upgrade the original stub once. Never regenerate a writer's edited tree.
 d=load(root+'D_RC2_HisHissness')
 old=list(d.get_editor_property('data'))
 assert [(n.get_editor_property('id'),str(n.get_editor_property('text'))) for n in old]==[
  (0,''),(1,'...'),(2,'Follow His Hissness outside.'),(3,'Let him sleep.'),(4,'...')]
 return write_lines(d)
def spawn(cls,x,y,z,label):
 return grid['spawn'](world,cls,x,y,z,label,'Residents')
def picture(book,title,x,y,z,animated=False):
 a=spawn(u.PaperFlipbookActor,x,y,z,title)
 c=sprite(a,book)
 if animated:c.play_from_start()
 a.set_actor_hidden_in_game(True)
 edit(a,hidden=True)
 tags(a,'RC_CatCast')
 return a
def shot(name,length,performers,cx):
 s=asset('LS_RC2_'+name,u.LevelSequence,u.LevelSequenceFactoryNew)
 s.set_display_rate(u.FrameRate(30,1))
 s.set_playback_start(0);s.set_playback_end(length)
 cam=spawn(u.CameraActor,cx,800,352,name+' camera')
 cam.set_actor_rotation(R(0,-25,-90),False)
 cam.get_component_by_class(u.CameraComponent).set_field_of_view(49.)
 bound=s.add_possessable(cam)
 c=s.add_master_track(u.MovieSceneCameraCutTrack).add_section()
 c.set_range(0,length)
 c.set_camera_binding_id(s.make_binding_id(bound,u.MovieSceneObjectBindingSpace.LOCAL))
 for a,start,end,keys in performers:
  b=s.add_possessable(a)
  vis=b.add_track(u.MovieSceneVisibilityTrack).add_section();vis.set_range(0,length)
  vis.set_completion_mode(u.MovieSceneCompletionMode.RESTORE_STATE)
  ch=vis.get_channels()[0];ch.set_default(False);ch.add_key(u.FrameNumber(0),start==0)
  if start:ch.add_key(u.FrameNumber(start),True)
  if end<length:ch.add_key(u.FrameNumber(end),False)
  if not keys:continue
  tr=b.add_track(u.MovieScene3DTransformTrack).add_section();tr.set_range(0,length)
  tr.set_completion_mode(u.MovieSceneCompletionMode.RESTORE_STATE)
  for f,x,y,z,size in keys:
   for i,v in enumerate((x,y,z,0,0,0,size,size,size)):
    tr.get_channels()[i].add_key(u.FrameNumber(f),float(v),interpolation=u.MovieSceneKeyInterpolation.LINEAR)
 a=spawn(u.LevelSequenceActor,cx,70,0,name)
 a.set_sequence(s)
 assert a.get_sequence()==s
 assert L.save_loaded_asset(s,False)
 log('Scene',name,len(s.get_bindings()))
 return a
def cat_interaction():
 # The normal E / gamepad action only sees BP_InteractionDetector. Keep the
 # old floor chest and its interaction sphere away from the cat's prompt.
 actors=E.get_all_level_actors()
 director,=[a for a in actors if isinstance(a,u.ReditusHouseChallenge)]
 cat=director.get_editor_property('cat')
 assert cat and cat.actor_has_tag('RC_HouseCat') and cat.get_editor_property('dialogue')
 cat.modify()
 cat.set_actor_location(V(-595,-66,44),False,True)
 pos=V(-588,-62,41)
 target=next((a for a in actors if a.actor_has_tag('RC_CatPrompt')),None)
 if not target:
  cls=L.load_blueprint_class('/Game/TurnBasedJRPGTemplate/Blueprints/Interactables/BP_InteractionDetector')
  target=u.SilkBuilder.place(E.get_editor_world(),cls,pos,u.Rotator()) if hasattr(u,'SilkBuilder') else E.spawn_actor_from_class(cls,pos)
  target.set_actor_label('RC | Talk to His Hissness')
  target.set_folder_path('Overlook/Family')
  tags(target,'RC_CatPrompt','RB_Detail')
 target.modify()
 target.set_actor_location(pos,False,True)
 edit(target,interactionRadius=56.,interactionText='His Hissness')
 director.modify()
 edit(director,cat_interaction=target)
 assert director.get_editor_property('cat_interaction')==target
 log('Cat interaction',target.get_name(),target.get_actor_location())

def build():
 global world
 # One-shot setup. In particular, preserve any dialogue the writer has filled in.
 for key in ('D_RC2_HisHissness','D_RC2_HissnessDefeat','LS_RC2_HissnessOutside','LS_RC2_HissnessDefeat'):
  if L.does_asset_exist(root+key):
   raise RuntimeError('House challenge already exists. Edit it in Unreal.')
 ask=lines('HisHissness')
 loss=lines('HissnessDefeat',True)
 assert E.load_level('/Game/maps/RediitCampV2')
 world=E.get_editor_world()
 assert not any(a.actor_has_tag('RC_HisHissness') for a in E.get_all_level_actors())
 seat=load(art+'F_RC2_HearthCat')
 cat=spawn(L.load_blueprint_class('/Game/OverworldBlueprints/NPCs/FlipbookNpc/QuestCharacters/Cat'),-598,-126,44,'His Hissness')
 edit(cat,dialogue=ask)
 p=cat.get_component_by_class(u.PaperFlipbookComponent)
 p.set_flipbook(seat);p.set_material(0,load('/Paper2D/MaskedLitSpriteMaterial'))
 p.set_relative_scale3d(V(1,1,1))
 p.set_relative_location(V(0,0,21-cat.get_component_by_class(u.CapsuleComponent).get_scaled_capsule_half_height()),False,False)
 tags(cat,'RB_Detail','RC_HouseCat')
 log('Pet',p.get_world_location(),p.get_world_scale(),cat.get_component_by_class(u.CapsuleComponent).get_scaled_capsule_half_height())
 battle=spawn(L.load_blueprint_class('/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleSceneActor'),0,212,3,'His Hissness battle')
 tags(battle,'RC_HisHissness')
 assert battle.get_editor_property('staticCamera')
 for side in ('playerSpawnLocations','enemySpawnLocations'):
  actors=battle.get_editor_property(side);assert len(actors)==4 and all(actors)
  log('Battle',side,[x.get_name() for x in actors])
 hero='/Game/Flipbooks/OverworldPlayerCharacterFlipbooks/'
 run=picture(art+'F_RC2_HearthRun','A dash outside',-441,44,22,True)
 sit=picture(art+'F_RC2_HearthCat','The victor',-187,182,22)
 monster=picture(art+'F_RC2_HissGuard','The transformation',-187,182,75,True)
 aug=picture(hero+'Augustus/right/AugustusRightIdle','Augustus at the door',-452,142,38)
 cae=picture(hero+'Ceaser/Right/CeaserRightIdle','Caesar at the door',-352,186,38)
 hurt=picture(hero+'Ceaser/Poses/CeaserDespairPose_FB','Caesar defeated',-350,186,38)
 down=picture(hero+'Augustus/Lift/AugustusKneeling_FB','Augustus defeated',-452,142,38)
 chase=shot('HissnessOutside',86,[
  (run,0,30,[(0,-411,55,22,1),(12,-329,125,25,1),(29,-188,182,22,1)]),
  (sit,30,43,[]),(monster,43,86,[(43,-187,182,23,.32),(52,-187,182,99,1.4),(57,-187,182,89,1.26)]),
  (aug,0,86,[]),(cae,0,86,[])],-322)
 back=shot('HissnessDefeat',105,[
  (down,0,105,[]),(hurt,0,105,[]),(monster,0,21,[(0,-187,182,89,1.26),(13,-187,182,89,1.26),(20,-187,182,24,.34)]),
  (sit,21,105,[])],-322)
 director=spawn(u.ReditusHouseChallenge,-443,50,0,'He That Ruleth thy Home')
 q=edit(u.DataTableRowHandle(),data_table=load('/Game/Reditus/Story/DT_QuestCatalog'),row_name='Story_CampSideQuests_HeRuleththyHome')
 edit(director,cat=cat,arena=battle,chase=chase,aftermath=back,defeat=loss,dialogue_class=L.load_blueprint_class('/DialoguePlugin/UI/DemoDialogueWidget'),
      seated=seat,fever=load(art+'F_RC2_HissFever'),rake=load(art+'F_RC2_HissRake'),quest=q)
 cat_interaction()
 assert E.save_current_level()
 log('House challenge saved')
if __name__=='__main__':build()
