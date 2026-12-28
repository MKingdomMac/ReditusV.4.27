"""Add the environmental boundary to the standalone overlook level."""
from pathlib import Path
import runpy
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Grid.py')).items() if not k.startswith('_')})
fence='/Game/StaticMeshes/AdvancedPuzzleConstructor/BluePrints/BP_LaserSimpleWall'
def boundary(world):
    assert world.get_path_name().startswith(root+'/RediitCampOverlook.')
    actors=list(E.get_all_level_actors())
    assert not any(a.actor_has_tag('RC_Perimeter') for a in actors)
    grove=L.load_asset(root+'/Art/M_RC2_Grove')
    assert grove
    back=next(a for a in actors if a.get_actor_label()=='RC | Valley')
    back.modify()
    back.static_mesh_component.modify()
    back.static_mesh_component.set_material(0,grove)
    back.set_actor_label('RC | Beyond the fence | woodland')
    for a in actors:
        if a.get_actor_label()=='RC | Rail':
            assert E.destroy_actor(a)
    # The visual boundary is just beyond the existing walk limit. No change to party travel.
    y=-583.
    cls=L.load_blueprint_class(fence)
    assert cls
    line=u.SilkBuilder.place(world,cls,V(-1600,y,-126),R(0,90,-90))
    line.set_actor_label('RC | Laser fence')
    line.set_folder_path('Overlook/Perimeter')
    line.modify()
    line.set_editor_property('Length',3200.)
    line.set_actor_scale3d(V(1,1,1))
    setp(line,tags=list(line.get_editor_property('tags'))+['RC_Perimeter'])
    # Keep the staging area peaceful when previewed directly from the map.
    line.set_actor_enable_collision(False)
    comp=line.get_component_by_class(u.InstancedStaticMeshComponent)
    log('wall',nm(cls),comp.get_instance_count(),*[q.to_tuple() for q in line.get_actor_bounds(False)])
    for i in range(comp.get_instance_count()):
        t=comp.get_instance_transform(i,True)
        log('beam',i,t.translation.to_tuple(),t.scale3d.to_tuple())
    for i,x in enumerate(range(-1600,1601,400)):
        post=spawn(world,u.StaticMeshActor,x,y,0,'Fence post %02d'%(i+1),'Perimeter')
        setp(post.static_mesh_component,static_mesh=mesh('FencePost'))
        post.static_mesh_component.set_collision_profile_name('NoCollision')
        setp(post,tags=['RC_Post'])
    log('woodland across fence')



