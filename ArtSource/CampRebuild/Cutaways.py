def cutaways(world):
 import unreal as u
 from pathlib import Path
 lib=u.EditorAssetLibrary
 assets={n:lib.load_asset('/Game/CampRebuild/Cinematics/'+n) for n in ('AugustusCantSleep','AugustusFrustrated','AugustusDarkRoot','AugustusLeavesCamp','Theresa','DistractHighPriest')}
 # Preserve the GUIDs and replace the previous shifted-tent tracks with real cutaways.
 # Also repair the existing upstairs decor bindings that have an exact counterpart.
 ids={24:'SM_Logcabin_Floor4_186',25:'SM_Logcabin_Floor_02_27',29:'SM_Logcabin_Window_3',31:'HighPriestHome_6',32:'SM_Logcabin_Floor3'}
 links=[]
 for name,s in assets.items():
  if name not in ['DistractHighPriest','Theresa']:continue
  for i in ([4] if name=='Theresa' else [8,9,10,16,17,18,19,24,25,26,27,28,29,30,31,32]):
   links.append('seq %s %s %s'%(s.get_path_name(),i,ids.get(i,'')))
 (Path(u.SystemLibrary.get_project_saved_directory()).resolve()/'CampLayout.txt').write_text('\n'.join(links))
 u.SystemLibrary.execute_console_command(world,'Camp.Layout apply')
 for name,s in assets.items():
  s.modify()
  count=0
  for i,b in enumerate(s.get_bindings()):
   label=str(b.get_display_name())
   if name=='DistractHighPriest':
    if i in ids:
     assert [o.get_name() for o in s.locate_bound_objects(b,world)]==[ids[i]]
     # Do not send the rebuilt upper floor back to street level.
     for t in list(b.get_tracks()):
      if '3DTransform' in t.get_class().get_name():b.remove_track(t)
    continue
   if label not in ['untitled1','untitled6']:continue
   if not list(s.locate_bound_objects(b,world)):continue
   for t in list(b.get_tracks()):
    if '3DTransform' in t.get_class().get_name():b.remove_track(t)
   if any('Visibility' in t.get_class().get_name() for t in b.get_tracks()):continue
   track=b.add_track(u.MovieSceneVisibilityTrack)
   sec=track.add_section()
   sec.set_range(s.get_playback_start(),s.get_playback_end())
   ch=list(sec.get_channels())[0]
   ch.set_default(False)
   if name=='AugustusFrustrated':
    ch.add_key(u.FrameNumber(value=s.get_playback_start()),True)
    ch.add_key(u.FrameNumber(value=int(round(4.2667*s.get_display_rate().numerator))),False)
   count+=1
  u.log('OBSERV staged '+name+' '+str(count))
 for s in assets.values():assert lib.save_loaded_asset(s,False)

