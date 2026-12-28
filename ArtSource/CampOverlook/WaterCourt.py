"""Fit the water household after Road.py. Preserve the existing well, main and all loot."""
from pathlib import Path
import runpy
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Grid.py')).items() if not k.startswith('_')})

def water_house(world):
    actors=E.get_all_level_actors()
    def find(label,x,y):
        matches=[a for a in actors if a.get_actor_label()=='RC | '+label and abs(a.get_actor_location().x-x)<3 and abs(a.get_actor_location().y-y)<3]
        assert len(matches)==1,(label,x,y,len(matches))
        return matches[0]
    def move(a,dx,dy):
        a.modify()
        a.set_actor_location(a.get_actor_location()+V(dx,dy,0),False,True)
    find('SM_Well_2',1177,1659)
    find('WaterMain',1405,1600)
    find('GirlChildFrontIdle',1090,1763)
    def put(key,asset,x,y,block=False):
        a=spawn(world,u.StaticMeshActor,x,y,0,key,'Water')
        c=a.static_mesh_component
        setp(c,static_mesh=asset,override_materials=[])
        c.set_collision_profile_name('BlockAll' if block else 'NoCollision')
        if block:c.set_collision_response_to_channel(u.CollisionChannel.ECC_CAMERA,u.CollisionResponseType.ECR_IGNORE)
        a.set_actor_enable_collision(block)
        setp(a,tags=['RC_WaterCourt','RC_'+key])
        return a
    if not any(a.actor_has_tag('RC_WaterCourt') for a in actors):
        move(find('Cistern',1602,1602),238,-342)
        move(find('OldLadyFrontIdle1',1420,1684),212,-291)
        move(find('OldManLeftIdle',1624,1754),63,-71)
        for a in actors:
            if a.get_actor_label().startswith('RC | T_HeremusFoliage'):
                p=a.get_actor_bounds(False)[0]
                if 1210<p.x<1730 and 960<p.y<1245:move(a,465,312)
        put('WaterHouse',mesh('WaterHouse'),1465,1240,True)
        put('CisternLine',mesh('CisternLine'),1465,1240,True)
        bucket=L.load_asset('/Game/StaticMeshes/MapProps/Buckets/SM_Bucket_2')
        assert bucket
        for i,(x,y,height,angle) in enumerate([(1554,1309,34,-16),(1601,1317,36,12),(1649,1307,32,-27),(1747,1370,35,22),(1793,1392,32,-4)]):
            a=put('Draw bucket '+str(i+1),bucket,x,y)
            a.set_actor_rotation(R(0,0,angle),True)
            o,e=a.get_actor_bounds(False)
            factor=min(height/max(2*e.z,1),38/max(2*e.x,2*e.y,1))
            a.set_actor_scale3d(V(factor,factor,factor))
            o,e=a.get_actor_bounds(False)
            a.set_actor_location(a.get_actor_location()+V(x-o.x,y-o.y,e.z-o.z+.4),False,True)
    find('Cistern',1840,1260)
    find('OldLadyFrontIdle1',1632,1393)
    find('OldManLeftIdle',1687,1683)
    placed=[a for a in E.get_all_level_actors() if a.actor_has_tag('RC_WaterCourt')]
    assert len(placed)==7
    for a in placed:log('court',a.get_actor_label(),a.get_actor_bounds(False))

