"""Placement for the saved DeepHeremus observatory and its original Airloft search site.
Run place() on a staging copy of the level. The caller validates before saving.
"""
import unreal as u
E=u.EditorLevelLibrary
L=u.EditorAssetLibrary
V=u.Vector
ROOT='/Game/Art/DeepHeremus/Observatory/'
def load(name):
 obj=L.load_asset(ROOT+name)
 assert obj,name
 return obj
def target():
 aa={a.get_name():a for a in E.get_all_level_actors()}
 shell=aa['Meshy_AI_Rustbound_Observatory_0811111738_texture_71']
 trigger=aa['TriggerVolume7_3']
 pickup=aa['CampWestLodgings']
 glint=aa['CampSearchWestLodgings']
 assert str(pickup.get_editor_property('salvage_id'))=='Ruins_WestLodgings'
 assert list(pickup.get_editor_property('display_actors'))==[glint]
 assert abs(shell.get_actor_location().x-10060)<1
 rooms=[a for a in aa.values() if isinstance(a,u.ReditusObservatory)]
 assert len(rooms)<=1
 return shell,trigger,pickup,glint,rooms
def place():
 shell,trigger,pickup,glint,rooms=target()
 pos=V(10068,-9804,768)
 if rooms:room=rooms[0]
 elif hasattr(u,'SilkBuilder'):
  room=u.SilkBuilder.place(E.get_editor_world(),u.ReditusObservatory.static_class(),pos,u.Rotator())
 else:room=E.spawn_actor_from_class(u.ReditusObservatory.static_class(),pos,u.Rotator())
 assert room and room.get_outer()==shell.get_outer()
 for a in (room,shell,trigger,pickup,glint):a.modify()
 room.set_actor_location(pos,False,True)
 room.set_actor_label('DH | Observatory | Reception')
 room.set_folder_path('Deep Heremus/Observatory')
 room.set_editor_property('tags',['DH_Observatory'])
 for key,part in [('foundation','Foundation'),('chamber','Chamber'),('furnishings','Furnishings'),('details','Details')]:
  comp=room.get_editor_property(key)
  mesh=load('SM_DH_Observatory_'+part)
  comp.set_static_mesh(mesh)
  assert comp.static_mesh==mesh
  u.log('OBSERV '+part+' '+str(comp.get_collision_enabled())+' '+str(comp.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN)))
 for key,value in [('exterior',shell),('threshold',trigger),('search_glint',glint),('town_shade',load('M_DH_Observatory_Surround'))]:
  room.set_editor_property(key,value)
 # Collision is now the apron, entrance, perimeter and individual furnishings.
 shell.static_mesh_component.set_collision_profile_name('NoCollision')
 shell.static_mesh_component.set_editor_property('cast_shadow',False)
 trigger.set_actor_location(V(10068,-9804,857),False,True)
 trigger.set_actor_scale3d(V(2.81,1.57,1.0))
 pickup.set_actor_location(V(10281,-9759,778),False,True)
 pickup.set_editor_property('reach',86.)
 pickup.set_editor_property('search_label',u.Text('Search the reception desk'))
 glint.set_actor_location(V(10281,-9766,771),False,True)
 return room
def verify():
 shell,trigger,pickup,glint,rooms=target()
 assert len(rooms)==1
 a=rooms[0]
 for key,ref in [('exterior',shell),('threshold',trigger),('search_glint',glint),('town_shade',load('M_DH_Observatory_Surround'))]:
  assert a.get_editor_property(key)==ref,key
 for k in ['foundation','chamber','furnishings','details']:
  c=a.get_editor_property(k)
  assert c.static_mesh==load('SM_DH_Observatory_'+k.title())
 assert str(shell.static_mesh_component.get_collision_profile_name())=='NoCollision'
 assert abs(glint.get_actor_location().x-10281)<1 and abs(pickup.get_actor_location().x-10281)<1
 return a

