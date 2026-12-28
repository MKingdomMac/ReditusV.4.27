"""Garden and green bank. Run once after building the north edge."""
from pathlib import Path
import runpy
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Grid.py')).items() if not k.startswith('_')})
layout=runpy.run_path(str(Path(__file__).parent/'BankLayout.py'))
height=layout['height']
prologue='/Game/StaticMeshes/PrologueMeshes/HD2D3DPixelArtMeshes/'
green='/Game/Flipbooks/MiscAssets/Trees/GreenSwaying/Animated_Tree2'

def plant(world):
    assert world.get_path_name().startswith(root+'/RediitCampOverlook.')
    aa=E.get_all_level_actors()
    assert not any(a.actor_has_tag('RC_Wind') for a in aa)
    grove,=[a for a in aa if 'woodland' in a.get_actor_label()]
    grove.modify()
    grove.set_actor_location(V(0,-6800,0),False,True)
    grove.set_actor_scale3d(V(4,1,3.55))
    ground=spawn(world,u.StaticMeshActor,0,0,0,'Green bank','Timberline')
    setp(ground,tags=['RC_Greenbank'])
    setp(ground.static_mesh_component,static_mesh=mesh('Greenbank'))
    ground.static_mesh_component.set_collision_profile_name('NoCollision')
    ground.set_actor_enable_collision(False)
    assets={k:L.load_asset(root+'/Art/F_RC2_'+k) for k in ['GardenPear','BluffOak','SilverBirch','SaltPine']}
    assets['Green']=L.load_asset(green)
    soft=L.load_asset(root+'/Art/M_RC2_Canopy')
    assert soft
    samples=set()
    def sway(a,x,n,z,k,h,rate,sign,light,rank):
        a.modify()
        c=a.get_component_by_class(u.PaperFlipbookComponent)
        c.modify()
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_flipbook(assets[k])
        if rank>=0:c.set_material(0,soft)
        c.set_collision_profile_name('NoCollision')
        a.set_actor_enable_collision(False)
        c.set_play_rate(rate*(.21 if k=='Green' else 1.))
        c.set_looping(True)
        c.play()
        a.set_actor_rotation(R(-17 if rank<0 else -8,0,0),True)
        scale=h/192.
        if k=='Green':
            scale=h/(2*a.get_actor_bounds(False)[1].z)
            rgb=(.57,.53,.49)
        else:
            rgb=[(1.,.96,.9),(.86,.88,.90),(.74,.81,.88),(.65,.75,.87),(1.,1.,1.)][rank]
        c.set_sprite_color(u.LinearColor(*(v*light for v in rgb),1.))
        a.set_actor_scale3d(V(sign*scale*(1. if rank<0 else .86+.28*abs(math.sin(x*.09))),scale,scale))
        if k=='Green':
            centre,extent=a.get_actor_bounds(False)
            up=a.get_actor_up_vector()
            foot=centre-up*(extent.z/up.z)
            a.set_actor_location(a.get_actor_location()+V(x,-n,z-4)-foot,False,True)
        else:
            a.set_actor_location(V(x,-n,z-.022*h),False,True)
        if k not in samples or rank<0:
            log('Sway',k,c.get_flipbook_length_in_frames(),a.get_actor_location(),a.get_actor_bounds(False))
        if rank>=0:
            setp(a,tags=['RC_Wind']+(['RC_SwaySample'] if k not in samples else []))
            samples.add(k)
    for side,x,n,h,rate,k,sign in [('West',-485,1034,246,1.02,'GardenPear',1),('East',488,1041,235,.88,'SilverBirch',-1)]:
        a=next((t for t in aa if t.actor_has_tag('RC_GardenTree') and side in t.get_actor_label()),None)
        if not a:a=spawn(world,u.PaperFlipbookActor,x,-n,0,'Garden tree '+side,'North/Rose garden')
        setp(a,tags=['RC_GardenTree'])
        sway(a,x,n,0,k,h,rate,sign,1.,-1)
    trees,bushes=layout['design']()
    for i,(x,n,k,h,rate,sign,light,rank) in enumerate(trees):
        z=height(x,n)
        a=spawn(world,u.PaperFlipbookActor,x,-n,z,'%s %03d'%(k,i+1),'Timberline/Trees')
        sway(a,x,n,z,k,h,rate,sign,light,rank)
    mat=L.load_asset(prologue+'Sprytile_Set_Town_01_Inst')
    kit={j:L.load_asset(prologue+'Garden_Bush_%02d'%j) for j in (1,2,3)}
    assert mat and all(kit.values())
    for i,(x,n,j,scale) in enumerate(bushes):
        z=height(x,n)
        a=spawn(world,u.StaticMeshActor,x,-n,z,'Prologue bush %03d'%(i+1),'Timberline/Prologue')
        setp(a,tags=['RC_PrologueBush'])
        c=a.static_mesh_component
        setp(c,static_mesh=kit[j],override_materials=[mat])
        c.set_collision_profile_name('NoCollision')
        a.set_actor_enable_collision(False)
        a.set_actor_rotation(R(0,0,90),True)
        a.set_actor_scale3d(V(scale,scale,scale))
        centre,ext=a.get_actor_bounds(False)
        a.set_actor_location(a.get_actor_location()+V(x-centre.x,-n-centre.y,z-11+ext.z-centre.z),False,True)
        if i<3:log('Bush',nm(kit[j]),a.get_actor_bounds(False))
    log('Timberline',len(trees),len(bushes))

