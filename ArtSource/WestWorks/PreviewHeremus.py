"""Run in the UE4.27 editor with Heremus open. Adds the saved look to this map, leaving the level unsaved."""
import unreal as u
L=u.EditorAssetLibrary
E=u.EditorLevelLibrary
def prop(o,**kw):
 for k,v in kw.items():o.set_editor_property(k,v)
 return o

def preview(mi):
 pos=u.Vector(-16700,-7350,1200)
 label='WW HD-2D | West preview'
 v=next((a for a in E.get_all_level_actors() if a.get_actor_label()==label),None)
 if v is not None:
  u.log("The western preview already exists. Enable it in the World Outliner.")
  return
 v=E.spawn_actor_from_class(u.PostProcessVolume,pos,u.Rotator())
 assert v
 try:
  v.set_actor_label(label)
  v.set_folder_path('Heremus West')
  v.set_actor_location(pos,False,True)
  v.set_actor_scale3d(u.Vector(1,1,1))
  b=v.get_actor_bounds(False)[1]
  u.log('WWPP initial bounds '+str(b))
  assert min(b.x,b.y,b.z)>1
  v.set_actor_scale3d(u.Vector(7450/b.x,6260/b.y,3340/b.z))
  prop(v,priority=72.,blend_radius=475.,blend_weight=1.,enabled=True,unbound=False)
  settings=v.get_editor_property('settings')
  blend=prop(u.WeightedBlendable(),weight=1.,object=mi)
  group=prop(u.WeightedBlendables(),array=[blend])
  prop(settings,weighted_blendables=group)
  prop(v,settings=settings)
  wa=v.get_editor_property('settings').get_editor_property('weighted_blendables').get_editor_property('array')
  assert len(wa)==1 and wa[0].get_editor_property('object')==mi
  p,b=v.get_actor_bounds(False)
  assert abs(b.x-7450)<5 and p.x+b.x+475 < -8500 and not v.get_editor_property('unbound')
  u.log('WWPP placed '+str((p,b,wa)))
 except:
  E.destroy_actor(v)
  raise

assert E.get_editor_world().get_name()=='Heremus' and not E.get_pie_worlds(False), 'Open Heremus and stop Play first.'
mi=L.load_asset('/Game/Art/Heremus/WestWorks/MI_PP_HeremusWest')
assert mi
previous=E.get_selected_level_actors()
try:
 with u.ScopedEditorTransaction('Preview HD-2D in western Heremus'):
  preview(mi)
finally:
 E.set_selected_level_actors(previous)

