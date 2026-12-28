"""V2 performances. Apply once to the clean, retargeted scenes via the staging editor.
The keys below are in the original 30 fps display time. Keep event timing,
dialogue and PaperZD tracks intact. The V2 house cuts and camera offsets below
replace the old tent materials and align the actors with the new doorways.
"""
import unreal as u
from pathlib import Path
import json
E=u.EditorLevelLibrary
L=u.EditorAssetLibrary
world=E.get_editor_world()
assert world.get_name()=='RediitCampV2'
records={}
edited={}
def scene(name):
 global seq,groups
 seq=L.load_asset('/Game/CampOverlook/LS_RC2_'+name)
 assert seq and seq.get_display_rate().numerator==30,name
 groups=list(seq.get_bindings())
 edited[name]=seq
 seq.modify()

def beat(index,label,*points):
 # Use the bound actor for picture-only sprites. Give a live NPC's actual
 # flipbook a child track so that its collision and interaction volume stay put.
 b=groups[index]
 assert str(b.get_display_name())==label,(seq.get_name(),index,label,str(b.get_display_name()))
 actor,=list(seq.locate_bound_objects(b,world))
 if actor.get_class().get_name()!='PaperFlipbookActor':
  components=[c for c in actor.get_components_by_class(u.PaperFlipbookComponent) if c.get_name()=='PaperFlipbook']
  if not components:components=list(actor.get_components_by_class(u.PaperFlipbookComponent))
  sprite=components[0]
  assert sprite.get_editor_property('mobility')==u.ComponentMobility.MOVABLE
  b=seq.add_possessable(sprite)
  assert b.is_valid()
  b.set_parent(groups[index])
  assert list(seq.locate_bound_objects(b,actor))==[sprite],(label,b.get_display_name())
 tracks=[t for t in b.get_tracks() if isinstance(t,u.MovieScene3DTransformTrack)]
 tr=tracks[0] if tracks else b.add_track(u.MovieScene3DTransformTrack)
 tr.modify()
 start,end=points[0][0],points[-1][0]
 assert 0<=start<end<seq.get_playback_end() and all(a[0]<z[0] for a,z in zip(points,points[1:])),label
 assert len(points[0])==len(points[-1])==1
 row=len(tr.get_sections())
 assert row<=1,(seq.get_name(),label,row)
 part=tr.add_section()
 part.set_range(start,end+1)
 part.set_row_index(row)
 u.SystemLibrary.execute_console_command(world,'Camp.Restore gesture '+part.get_path_name())
 for axis,ch in enumerate(list(part.get_channels())[:3]):
  ch.set_default(0.)
  for p in points:
   v=(p[1:] + (0,0,0))[axis]
   ch.add_key(u.FrameNumber(p[0]),float(v),interpolation=u.MovieSceneKeyInterpolation.AUTO)
 records.setdefault(seq.get_name(),[]).append([index,label,part.get_path_name(),len(points),start,end])

# A lean over the annals, then a pause to collect his thoughts.
scene('Annalsoftime')
beat(0,'CultLeader',(0,),(11,-1,0,-2),(28,-1,0,-2),(45,),(89,),(102,2),(125,))

# Earlier memory. Cid hesitates before the shaking and braces as it starts.
scene('CorydonDuesIntro')
beat(19,'BP_NPCSequenceActor4',(483,),(504,-4),(523,-4),(549,),(1285,),(1303,-4),(1315,2,0,-2),(1323,4,0,-2),(1347,))
beat(33,'CaeserScrapSwordIdle2',(2714,),(2732,-5,-2),(2803,-5,-2),(2816,-2),(2834,),(3027,),(3040,-3),(3089,))
beat(34,'AugustusRifleIdle3',(2741,),(2760,4),(2783,4),(2804,),(2932,),(2942,0,0,-2),(2958,))

# Arrival. The halt reads before the disappointed pose. Caesar answers a beat late.
scene('AugustusFrustrated')
beat(2,'AugustusRightIdle',(19,),(28,4),(34,4),(43,))
beat(11,'IdleCeaser',(137,),(146,-3),(152,-3),(165,))
beat(12,'AugustusLeftIdle',(132,),(147,-6),(156,-6),(165,))
beat(13,'AugustusArgueingPose',(166,),(171,-6),(178,-5),(190,))
beat(14,'CeaserArguePose',(167,),(173,-3),(182,4),(190,))
beat(15,'AugustusWifeFrontIdle',(172,),(182,0,5),(200,0,5),(223,))

# Porridge. The three close-spaced dialogue pauses use authored pose switches.
scene('AugustusDarkRoot')
beat(6,'AugustWifeRightIdle',(0,),(8,5),(17,5),(32,),(53,),(60,3),(75,))
beat(11,'CeaserDespairPose',(18,),(27,0,0,-3),(45,0,0,-3),(59,))
beat(4,'AugustusBackIdle',(24,),(33,-4),(48,-4),(61,))

# Sleepless night. A slower pacing stop, startle, then a rush to catch up.
scene('AugustusCantSleep')
beat(13,'AugustusDisappointedIdle2',(71,),(81,1,0,-2),(91,0,0,-2),(98,))
beat(26,'AugustusInThought3',(150,),(173,-6),(204,-6),(219,-3),(247,-3),(274,))
beat(16,'CeaserShocked2',(212,),(215,4,0,3),(220,3),(223,))
beat(18,'ceaserfrontidleidle',(250,),(255,-4,1),(263,-4),(270,))
beat(19,'ceaserleftidle2',(274,),(296,-6),(305,-6),(331,-2),(360,))
beat(21,'AugustusRightIdle3',(313,),(337,3),(341,3),(362,))

# At the threshold. The two leave at different times. His mother follows one step.
scene('AugustusLeavesCamp')
beat(5,'AugustusWifeBackIdle',(24,),(46,0,-7),(61,0,-7),(74,))
beat(8,'AugustusFrontIdle4',(61,),(66,-2),(73,))
beat(11,'ceaserfrontidleidle4',(63,),(75,-5),(81,-5),(89,))
beat(14,'AugustusWife1Bye',(90,),(96,4),(103,))
beat(16,'AugustusWifeFrontIdle2',(104,),(115,0,4),(125,0,4),(147,))

# Crowd gathers. Staggered steps lead to the drone's first lift and a shared laugh.
scene('Augustusmetbycamppeople')
beat(7,'OldLadyLeftIdle',(103,),(122,-5),(163,-5),(186,))
beat(12,'LeaderLeftIdle',(93,),(110,-6),(129,-6),(150,),(330,),(354,4),(376,))
beat(13,'CultManFrontIdle3',(93,),(101,0,6),(125,0,6),(139,))
beat(14,'CultManFrontIdle4',(104,),(117,0,4),(147,0,4),(175,))
beat(10,'IdleCeaser3',(150,),(164,4),(183,),(422,),(436,-4),(470,))
beat(21,'DroneIdleMoving',(342,),(369,0,0,-5),(379,0,0,5),(389,0,0,14),(402,0,0,10),(416,),(481,),(493,7,0,7),(504,11,0,8),(528,))
beat(24,'AugustusLaughing',(381,),(387,-2,0,-2),(395,),(402,-1,0,-2),(414,))
beat(25,'CaesrLaughin',(388,),(393,1,0,-2),(398,),(406,1,0,-2),(415,))
beat(27,'Theresafrontidle',(496,),(511,0,5),(528,0,5),(562,))

# A pause at reception, or a diversion and a dash through the doorway.
scene('AugustusWaits')
beat(0,'CultWomanSecretary',(98,),(110,-4),(123,-4),(130,),(138,-2,0,-2),(148,))
beat(2,'CultWomanFront3',(47,),(61,0,4),(76,0,4),(89,))
beat(4,'CultWomanFront4',(120,),(128,0,4),(136,0,4),(148,))
scene('DistractHighPriest')
beat(34,'CultWomanSecretary',(55,),(69,-3),(79,-4),(85,4,0,1),(96,2),(117,))
beat(5,'AugustusBackIdle3',(57,),(68,-3),(75,-3),(81,))
beat(4,'CultWomanrightidle3',(80,),(87,6),(102,6),(122,))
scene('highpriestchasinggirl')
beat(4,'CeaserShocked6',(5,),(9,-4,0,3),(14,-4),(31,),(72,),(78,2),(89,))
beat(5,'AugustusFuckedUpPose2',(5,),(13,-5),(19,-5),(43,))
beat(16,'CultWomanLeftIdle',(69,),(72,3),(76,))
beat(10,'LeaderLeftIdle2',(72,),(77,-6),(81,-6),(89,))
beat(3,'IdleCeaser4',(97,),(115,6),(133,6),(165,))
beat(23,'CultLeader',(137,),(150,0,-5),(162,0,-5),(172,-2,0,-1),(184,))

# The patronage conversation. A small bow and a private aside.
scene('DealtWithBAndits')
beat(11,'CultLeader',(11,),(27,0,3),(39,0,3),(58,),(145,),(159,2),(169,2),(174,))
beat(8,'BP_AugustusSequenceActor2',(69,),(85,0,-3,-3),(90,0,-3,-3),(108,))
beat(9,'BP_CaeserSequenceActor2',(112,),(127,-6),(136,-6),(158,))
beat(7,'BP_AirloftSequenceActor3',(96,),(118,0,0,6),(143,0,0,4),(167,))

# Theresa interrupts the departure. Close the distance, then give her space.
scene('TheresaDesertRose')
beat(5,'AugustusLeftIdle2',(113,),(131,-5),(183,-5),(211,))
beat(6,'CeaserRightIdle',(115,),(131,5),(151,5),(188,))
beat(9,'CeaserShocked7',(242,),(246,-6,0,2),(252,-6),(288,))
beat(10,'TheresaLaughing',(244,),(252,-2,0,-2),(258,),(265,-2,0,-2),(284,))
scene('Theresa')
beat(7,'AugustusBackIdle2',(77,),(96,3),(110,3),(121,),(142,),(157,-3),(170,))
beat(11,'CaesrLaughin2',(37,),(44,1,0,-2),(49,),(56,1,0,-2),(67,),(98,),(109,-4),(119,))
beat(12,'TheresaAngry_Flipbook',(46,),(59,5),(84,5),(111,))
beat(13,'CeaserShocked5',(121,),(125,-4,0,3),(132,-4),(152,))
scene('TheresaSayNO')
beat(2,'CeaserRightIdle2',(4,),(11,-7),(22,-7),(46,),(66,),(75,-7),(103,-7),(143,))
beat(6,'TheresaArguingPose',(71,),(77,-6),(93,-6),(118,))
beat(9,'AugustusLeftIdle2',(81,),(95,-4),(115,-4),(141,))
scene('SayYestoTheresa')
beat(4,'AugustusLeftIdle2',(8,),(22,5),(49,5),(71,))
beat(2,'Theresaleftidle3',(60,),(66,3),(77,3),(89,))
beat(3,'CeaserRightIdle2',(60,),(69,-3),(78,-3),(89,))

# Workbench lessons. Lean in, wait, then recoil at the sparks.
scene('CraftTutorial')
beat(1,'AugustusRightIdle7',(7,),(21,6),(30,6),(48,))
beat(2,'CultmanLeftIdle',(20,),(29,-4),(43,-4),(61,))
beat(3,'DroneIdleMoving_FB',(18,),(38,5,0,6),(53,3,0,5),(74,))
scene('CraftTutorial2')
beat(5,'CultManBackIdle',(47,),(71,0,-4),(87,0,-4),(97,0,3),(118,))
beat(0,'IdleCeaser5',(84,),(95,-5),(103,-5),(138,))
beat(6,'DroneIdleMoving_FB',(68,),(86,0,0,-5),(95,0,0,9),(115,0,0,4),(137,))
scene('DroneMalf')
beat(0,'IdleDrone1',(0,),(3,4,0,4),(6,-3,0,1),(9,4,0,2),(14,-6,0,-4),(19,4,0,-8),(29,-2,0,-14),(46,0,0,-12),(55,2,0,-9),(69,-1,0,-13),(94,0,0,-12),(113,0,0,-5),(132,0,0,2),(149,))

# The three remaining sequences contain only nested shots or a fade.
assert len(edited)==18
def cutaway(name,shell_label,keys):
 seq=L.load_asset('/Game/CampOverlook/LS_RC2_'+name)
 groups=list(seq.get_bindings())
 shell,=[b for b in groups if str(b.get_display_name())==shell_label]
 target,=list(seq.locate_bound_objects(shell,world))
 assert target.actor_has_tag('RC_RuinHome')
 assert not any(isinstance(t,u.MovieSceneVisibilityTrack) for t in shell.get_tracks())
 seq.modify()
 # A tent material cannot address the walls, shutters and lanterns in V2.
 # Key the whole exterior instead. The interior is a separate actor.
 legacy=0
 for b in groups:
  if str(b.get_display_name())!='StaticMeshComponent0':continue
  for t in list(b.get_tracks()):
   if t.get_class().get_name()!='MovieScenePrimitiveMaterialTrack':continue
   assert str(b.get_parent().get_display_name())==shell_label
   b.remove_track(t)
   legacy+=1
 assert legacy==(2 if name=='AugustusCantSleep' else 1)
 tr=shell.add_track(u.MovieSceneVisibilityTrack)
 s=tr.add_section()
 s.set_range(seq.get_playback_start(),seq.get_playback_end())
 s.set_completion_mode(u.MovieSceneCompletionMode.RESTORE_STATE)
 c=s.get_channels()[0]
 c.set_default(keys[0][1])
 for f,on in keys:c.add_key(u.FrameNumber(f),on)
 return seq

def house_cuts():
 return [cutaway(name,label,keys) for name,label,keys in [
   ('AugustusFrustrated','untitled1',[(0,True),(128,False)]),
   ('AugustusDarkRoot','untitled1',[(0,False)]),
   ('AugustusCantSleep','untitled1',[(0,False),(250,True)]),
   ('AugustusLeavesCamp','untitled1',[(0,False)]),
   ('Theresa','untitled6',[(0,False)])]]

def restage():
 # Reframe the V1 cameras for the V2 sightlines. Keep cut times, event keys
 # and lens settings, including the camera cuts in the parent sequences.
 def rekey(index,*values):
  b=groups[index]
  t,=[t for t in b.get_tracks() if isinstance(t,u.MovieScene3DTransformTrack)]
  s=t.get_sections()[0]
  assert not s.has_start_frame()
  s.modify()
  for c,v in zip(list(s.get_channels()),values):
   if v is None:continue
   ks=list(c.get_keys())
   arr=v if isinstance(v,list) else [v]*max(1,len(ks))
   assert len(arr)==max(len(ks),1),(seq.get_name(),index,c.get_name(),len(ks))
   c.set_default(float(arr[0]))
   for k,y in zip(ks,arr):k.set_value(float(y))

 def place(indices,x,y,z=None):
  for index in indices:
   b=groups[index]
   actor,=list(seq.locate_bound_objects(b,world))
   assert actor.get_class().get_name()=='PaperFlipbookActor',actor
   p=actor.get_actor_location()
   t=next((t for t in b.get_tracks() if isinstance(t,u.MovieScene3DTransformTrack)),None) or b.add_track(u.MovieScene3DTransformTrack)
   t.modify()
   row=len(t.get_sections())
   assert all(q.has_start_frame() for q in t.get_sections())
   part=t.add_section()
   part.set_range(0,seq.get_playback_end())
   part.set_row_index(row)
   part.set_completion_mode(u.MovieSceneCompletionMode.RESTORE_STATE)
   u.SystemLibrary.execute_console_command(world,'Camp.Restore gesture '+part.get_path_name())
   for c,v in zip(list(part.get_channels())[:3],[x-p.x,y-p.y,0 if z is None else z-p.z]):
    c.set_default(float(v))
    c.add_key(u.FrameNumber(0),float(v))
    c.add_key(u.FrameNumber(seq.get_playback_end()-1),float(v))

 # The family door is at -443. Leave a clear walking lane between the
 # writing desk at the back and the two beds on the east wall.
 scene('AugustusFrustrated')
 rekey(0,-493,1250,673,0,-28.6,-90)
 place([2,3,4],-554,103)
 rekey(5,[-554,-443],103)
 rekey(6,-443,[103,-142])
 rekey(7,-443,775,490,0,-24,-90)
 place([11,14],-541,-178)
 place([12,13],-351,-178)
 place([15],-447,-276)
 rekey(19,[-526,-438,-438],[95,95,-114])
 scene('AugustusDarkRoot')
 rekey(2,-443,-10,0,0,0,0,1,1,1)
 rekey(0,-443,639,502,0,-27,-90)
 place([4,7,9],-368,-188)
 place([5,8,10,11],-517,-188)
 place([6],-444,-269)
 rekey(12,[-368,-443],[-188,-90])
 scene('AugustusCantSleep')
 rekey(6,-443,-10,0,0,0,0,1,1,1)
 rekey(7,-443,1210,673,0,-25,-90)
 place([9],-579,-162)
 place([10],-270,-350,46)
 rekey(11,[-579,-443],-162)
 place([12,13],-443,-162)
 rekey(14,-443,[-162,99])
 place([15,16],-336,-302,39)
 rekey(17,[-336,-416],[-302,134],38)
 place([18,19],-416,134,36)
 place([20,21,26],-508,106,36)
 place([22],-269,-218,45)
 scene('AugustusLeavesCamp')
 rekey(3,-443,-10,0,0,0,0,1,1,1)
 rekey(0,-443,1170,610,0,-25,-90)
 place([5],-370,-67)
 rekey(6,-473,[-284,-124])
 place([7],-473,-284)
 place([8],-473,-124)
 place([9],-411,-284)
 rekey(10,-411,[-284,-125])
 place([11],-411,-125)
 rekey(12,[-370,-397],[-67,-116])
 rekey(13,[-473,-466],[-124,105])
 place([14],-408,-120)
 place([16],-371,-117)
 rekey(15,[-424,-435],[-125,155])
 # The goodbye sprite already contains Caesar and his mother.
 def visible(index,keys):
  t,=[t for t in groups[index].get_tracks() if isinstance(t,u.MovieSceneVisibilityTrack)]
  s,=list(t.get_sections())
  s.modify()
  ch=s.get_channels()[0]
  for key in list(ch.get_keys()):ch.remove_key(key)
  ch.set_default(keys[0][1])
  for frame,on in keys:ch.add_key(u.FrameNumber(frame),on)
 visible(5,[(0,True),(74,False)])
 visible(11,[(0,False),(60,True),(90,False)])
 visible(13,[(0,False),(74,True),(115,False)])
 visible(15,[(0,False),(104,True),(135,False)])
 walk,=[t for t in groups[13].get_tracks() if isinstance(t,u.MovieScene3DTransformTrack)]
 section=walk.get_sections()[0]
 section.modify()
 for channel,at_gate,offscreen in zip(list(section.get_channels())[:2],[-466.,105.],[-467.,464.]):
  keys=list(channel.get_keys())
  assert len(keys)==2 and keys[1].get_time().frame_number.value==90
  keys[1].set_value(at_gate)
  channel.add_key(u.FrameNumber(114),offscreen,interpolation=u.MovieSceneKeyInterpolation.AUTO)

 scene('Theresa')
 rekey(2,-1340,2900,0,0,0,0,1,1,1)
 rekey(0,-1340,3480,448,0,-26,-90)
 place([6],-1373,2778)
 place([7],-1198,2640)
 rekey(9,-1373,[2778,2660])
 place([11,13,15,16],-1373,2660)
 place([12,14],-1462,2570)

 # Put the camp behind the speakers at the south exit and maintain the
 # line of action for both responses. Keep the original travel durations.
 scene('TheresaDesertRose')
 rekey(0,[-72,-482],3818,134)
 rekey(1,-251,4690,427,0,-23,-90)
 rekey(7,[50,-276])
 rekey(8,[50,-270])
 scene('SayYestoTheresa')
 place([5],-482,3818,134)
 rekey(0,-320,4550,361,0,-22,-90)
 scene('TheresaSayNO')
 place([13],-482,3818,134)
 rekey(0,-308,4680,421,0,-23,-90)
 rekey(7,-130,4490,306,0,-21,-90)
 rekey(4,[-271,-128])
 place([6],-128,3806)
 # Lower the camera beneath the raised apartment floor.
 scene('DistractHighPriest')
 rekey(14,20232,-8850,29769,0,-8,-90)

def save_performances():
 # house_cuts updates the same five loaded sequence objects before saving.
 assert len(house_cuts())==5
 restage()
 for key,asset in edited.items():
  assert L.save_loaded_asset(asset,False),key
 u.log('Saved %d V2 performance sequences'%len(edited))

if __name__=='__main__':
 save_performances()
