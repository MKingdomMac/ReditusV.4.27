# Each director, event track and binding ID survives duplication. Only camera positions and set references change.
def stage(world, data, dst):
 import unreal as u
 from pathlib import Path
 e=u.EditorLevelLibrary
 lib=u.EditorAssetLibrary
 tools=u.AssetToolsHelpers.get_asset_tools()
 shots={}
 links=[]
 target=dst+'/Cinematics'
 lib.make_directory(target)
 for path,bindings in data.items():
  if not path.startswith('/Game/CampV2/Cinematics/'):continue
  name=path.split('/')[-1]
  asset=tools.duplicate_asset(name,target,lib.load_asset(path))
  assert asset and asset.get_path_name().startswith(target+'/')
  shots[name]=asset
  groups=list(asset.get_bindings())
  assert len(groups)==len(bindings)
  for i,(label,actors) in enumerate(bindings):
   if actors:
    assert str(groups[i].get_display_name())==label
    links.append(' '.join(['seq',asset.get_path_name(),str(i)]+actors))
  u.log('OBSERV duplicate '+name)
 out=Path(u.SystemLibrary.get_project_saved_directory()).resolve()/'CampLayout.txt'
 out.write_text('\n'.join(links))
 u.SystemLibrary.execute_console_command(world,'Camp.Layout apply')
 assert len(shots)==21
 # Keep all timing, audio, gameplay and dialogue events intact. Reframe the new backgrounds.
 offsets={'AugustusFrustrated':(-20,0,10),'AugustusCantSleep':(25,0,12),'AugustusDarkRoot':(-15,0,8),
   'AugustusLeavesCamp':(18,0,12),'Augustusmetbycamppeople':(-12,0,7),
   'DistractHighPriest':(10,0,8),'highpriestchasinggirl':(-24,0,10),'DealtWithBAndits':(6,0,4),
   'CraftTutorial':(-22,0,10),'CraftTutorial2':(18,0,8),'Theresa':(22,0,14),
   'TheresaDesertRose':(-16,0,8),'TheresaSayNO':(14,0,9),'SayYestoTheresa':(-12,0,8)}
 for name,asset in shots.items():
  if name in offsets:
   for b in asset.get_bindings():
    if not b.get_possessed_object_class() or 'CameraActor' not in b.get_possessed_object_class().get_name():continue
    for t in b.get_tracks():
     if '3DTransform' not in t.get_class().get_name():continue
     for s in t.get_sections():
      for c,d in zip(list(s.get_channels())[:3],offsets[name]):
       if not d:continue
       if c.has_default():c.set_default(c.get_default()+d)
       for key in list(c.get_keys()):key.set_value(key.get_value()+d)
  for t in asset.get_master_tracks():
   for s in t.get_sections():
    if hasattr(s,'get_sequence') and s.get_sequence() and s.get_sequence().get_name() in shots:
     s.set_sequence(shots[s.get_sequence().get_name()])
  for b,(_,expected) in zip(asset.get_bindings(),data['/Game/CampV2/Cinematics/'+name]):
   if expected:
    found=[o.get_name() for o in asset.locate_bound_objects(b,world)]
    assert found==expected,(name,expected,found)
  assert lib.save_loaded_asset(asset,False)
 n=0
 for a in e.get_all_level_actors():
  if isinstance(a,u.LevelSequenceActor):
   a.modify()
   a.set_sequence(shots[a.get_sequence().get_name()])
   n+=1
 assert n==21
 u.log('OBSERV placed sequences '+str(n))

