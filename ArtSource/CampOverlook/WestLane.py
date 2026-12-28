"""Exterior placements for the western fork. Keep the houses independent of dialogue."""
from pathlib import Path
import runpy
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Grid.py')).items() if not k.startswith('_')})
def west(world):
    actors=E.get_all_level_actors()
    assert not any(a.actor_has_tag('RC_WestRuin') for a in actors)
    folder='Homes/West lane'
    def item(key,x,y,z,yaw=0,s=1.,solid=False):
        a=spawn(world,u.StaticMeshActor,x,y,z,key,folder)
        a.set_actor_rotation(R(0,0,yaw),True)
        a.set_actor_scale3d(V(s,s,s))
        setp(a.static_mesh_component,static_mesh=mesh(key),override_materials=[])
        a.static_mesh_component.set_collision_profile_name('BlockAll' if solid else 'NoCollision')
        if solid:
            a.static_mesh_component.set_collision_response_to_channel(u.CollisionChannel.ECC_CAMERA,u.CollisionResponseType.ECR_IGNORE)
        a.set_actor_enable_collision(solid)
        setp(a,tags=['RC_WestRuin','RC_'+key])
        return a
    for key,x,y in [('WidowRuin',-1440,-1160),('DroneRuin',-2540,-1410)]:
        item(key,x,y,0,solid=True)
        for a in actors:
            if not a.get_actor_label().startswith(('RC | T_HeremusFoliage','RC | Scree')):continue
            p=a.get_actor_bounds(False)[0]
            if abs(p.x-x)<313 and y-374<p.y<y+127:
                a.modify()
                a.set_actor_location(a.get_actor_location()+V(381 if p.x>=x else -404,0,0),False,True)
    # The original idle drone flipbook hovers over the outdoor repair bench.
    actor=spawn(world,u.PaperFlipbookActor,-2415,-1329,96,'Drone workshop | service bench',folder)
    part=actor.get_component_by_class(u.PaperFlipbookComponent)
    part.set_mobility(u.ComponentMobility.MOVABLE)
    flip=L.load_asset('/Game/Flipbooks/OverworldPlayerCharacterFlipbooks/Drone/DroneIdleMoving_FB')
    assert flip
    part.set_flipbook(flip)
    part.set_collision_profile_name('NoCollision')
    actor.set_actor_enable_collision(False)
    setp(actor,tags=['RC_WestRuin','RC_ServiceBench'])
    actor.set_actor_rotation(R(-17,0,0),True)
    o,e=actor.get_actor_bounds(False)
    s=52/max(e.z*2,1)
    actor.set_actor_scale3d(V(s,s,s))
    o,e=actor.get_actor_bounds(False)
    actor.set_actor_location(actor.get_actor_location()+V(-2415-o.x,-1329-o.y,104-o.z),False,True)
    for i,(x,y) in enumerate([(-574,-559),(-733,-588),(-942,-709),(-1208,-808),(-1476,-921),(-1850,-947),(-2052,-1049),(-2253,-1106),(-2476,-1177)]):
        item('Track'+str(i%3),x,y,-.4,191+i%3*9,.75)
    for i,(x,y) in enumerate([(1820,-1370),(2049,-1394),(2185,-1486)]):
        item('Track'+str(i%3),x,y,199.7,-7 if i<2 else -82,.71)
    log('West lane ready')

