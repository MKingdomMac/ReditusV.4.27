"""Final Rediit Camp profile poses, indoor panes and an unobstructed Airloft close-up."""
from pathlib import Path
import unreal as u,runpy
src=Path(__file__).resolve().parent
stage=runpy.run_path(str(src/'HomeStage.py'))
art=runpy.run_path(str(src/'HomeImport.py'))
E,L,place,sprite,tags,log,V=[stage[k] for k in ('E','L','place','sprite','tags','log','V')]
def prepare():
 art['conversation']()
 # Reimport colour only. Exterior normal/emission, lamp and shader stay intact.
 name='T_RC2_Town'
 task=art['edit'](u.AssetImportTask(),automated=True,filename=str(src/(name+'.png')),destination_path=art['base'][:-1],destination_name=name,replace_existing=True,save=False)
 art['tools'].import_asset_tasks([task])
 assert task.imported_object_paths
 tex=L.load_asset(art['base']+name)
 art['edit'](tex,filter=u.TextureFilter.TF_NEAREST,srgb=True,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
  mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
 assert tex.blueprint_get_size_x()==1024
 art['save'](tex)
def frame():
 assert E.load_level('/Game/maps/RediitCampV2')
 actors={a.get_name():a for a in E.get_all_level_actors()}
 aug=actors['AugustusBackIdle2_2']
 sprite(aug,art['base']+'F_RC2_AugustusCounsel');tags(aug,'RC_Counsel')
 # Keep the two walkers and their dogs on the right, between the
 # back of the awning and the cistern. Points are local to the patrol.
 path=actors['PatrolPath2_2']
 positions=[(1020,556),(1452,565),(1500,816),(1072,859)]
 place(path,1261,699,3)
 path.set_editor_property('PathPoints',[V(x-1261,y-699,0) for x,y in positions])
 for key,x,y in [('FriendlyMovingNPC2_2',1074,755),('FriendlyMovingNPC6',1424,611)]:
  actor=actors[key]
  assert actor.get_editor_property('PatrolPath')==path,key
  place(actor,x,y,51)
 # Move the two dead bushes to the edge, clear of the training target.
 for key,x,y in [('Court_RCT_HeremusFoliage4_Mesh9_124',-632,222),('Court_RCT_HeremusFoliage2_Mesh2_125',-693,265)]:
  obj=actors[key]
  place(obj,x,y,obj.get_actor_location().z)
 assert E.save_current_level()
 log('Counsel and route saved')
def close_up():
 s=L.load_asset('/Game/CampOverlook/LS_RC2_Augustusmetbycamppeople')
 s.modify()
 cam=list(s.get_bindings())[20]
 assert str(cam.get_display_name())=='CameraComponent'
 # The authored camera cut occupies [379,381). Playback holds on 379.
 for tr in cam.get_tracks():
  label=str(tr.get_display_name())
  if label.startswith('Current Focal'):target=52.
  elif label.startswith('Manual Focus Distance'):target=1028.
  else:continue
  part=tr.get_sections()[0];part.modify()
  c=part.get_channels()[0]
  prev=c.get_default()
  assert prev>0
  if not c.get_keys():
   for f,val in [(378,prev),(379,target),(380,target),(381,prev)]:c.add_key(u.FrameNumber(f),float(val))
 assert L.save_loaded_asset(s,False)
 log('Airloft portrait set')
def spotlight():
 assert E.load_level('/Game/maps/RediitCampV2')
 actors={a.get_name():a for a in E.get_all_level_actors()}
 m=stage['kit']['material']('AirloftPortrait')
 drone=actors['DroneIdleMoving_20']
 drone.modify()
 c=drone.get_component_by_class(u.PaperFlipbookComponent)
 c.modify()
 c.set_custom_depth_stencil_value(227)
 c.set_render_custom_depth(True)
 vol=next((a for a in actors.values() if a.actor_has_tag('RC_AirloftPortrait')),None)
 if not vol:vol=E.spawn_actor_from_class(u.PostProcessVolume,V(0,0,690),u.Rotator())
 vol.set_actor_label('RC | Airloft introduction')
 tags(vol,'RC_AirloftPortrait')
 art['edit'](vol,enabled=False,unbound=True,priority=300.,blend_weight=1.)
 # UE 4.27's Python bridge cannot marshal a Material into an interface argument.
 settings=vol.get_editor_property('settings')
 entry=art['edit'](u.WeightedBlendable(),weight=1.,object=m)
 weights=art['edit'](settings.get_editor_property('weighted_blendables'),array=[entry])
 settings.set_editor_property('weighted_blendables',weights)
 vol.set_editor_property('settings',settings)
 assert vol.get_editor_property('settings').get_editor_property('weighted_blendables').get_editor_property('array')[0].get_editor_property('object')==m
 assert E.save_current_level()
 log('Airloft silhouette saved')
if __name__=='__main__':
 prepare()
 frame()
 close_up()
 spotlight()

