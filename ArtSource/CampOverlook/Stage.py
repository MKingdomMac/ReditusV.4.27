"""Build the isolated Rediit Camp lookout. Run in the staging editor with the Camp.Layout helper."""
from pathlib import Path
import runpy,math,random
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Grid.py')).items() if not k.startswith('_')})
def build():
    assert Path(u.SystemLibrary.get_project_directory()).resolve()==Path('E:/ReditusBuilds/Observatory/Game')
    level=root+'/RediitCampOverlook'
    assert not L.does_asset_exist(level)
    assert E.new_level(level)
    world=E.get_editor_world()
    rng=random.Random(520)
    def add(name,x,y,z=0,group='Lanes',s=1,yaw=0,block=False,tags=()):
        a=spawn(world,u.StaticMeshActor,x,y,z,name,group)
        a.set_actor_rotation(R(0,0,prop_yaw(name,yaw)),True)
        a.set_actor_scale3d(V(*s) if isinstance(s,tuple) else V(s,s,s))
        setp(a.static_mesh_component,static_mesh=mesh(name),override_materials=[])
        a.static_mesh_component.set_collision_profile_name('BlockAll' if block else 'NoCollision')
        a.set_actor_enable_collision(block)
        if tags:setp(a,tags=list(tags))
        return a
    # The playable surface and two lower contours are a single native continuous tile actor.
    cells={}
    for i in range(-18,18):
        top=-7+round(.85*math.sin(i*.44)+.56*math.cos(i*.26))
        end=6+round(math.sin(.49*i)+.6*math.sin(.91*i))
        for j in range(top-2,end+3):
            h=0 if top<=j<=end else -1 if top-1<=j<=end+1 else -3
            if abs(i)>13 and j<0:h-=1
            for k in range(-4,h+1):cells[i,j,k]='Loess'
    layers(world,[('River bluff | path and ledges',0,0,-100,True,cells)])
    cliff=next(a for a in E.get_all_level_actors() if isinstance(a,u.TileMapTerrainActor))
    cliff.modify()
    ground=L.load_asset(root+'/Art/M_RC2_Dunes')
    assert ground
    setp(cliff,default_terrain_material=ground,continuous_chamfer_width=31.,continuous_chamfer_depth=46.,continuous_edge_irregularity=14.,continuous_edge_wavelength=130.,continuous_cliff_corner_radius=34.,use_continuous_terrain_prototype=True)
    log('native cliff',len(cells),cliff.get_actor_bounds(False))
    add('Valley',0,-1660,0,'Horizon')
    for key,front,room,x,y in [('Pavilion','SunPavilion','SunRoom',-443,-10),('Awning','IndigoShelter','MineRoom',522,-170)]:
        add(front,x,y,group=key,tags=('RB_Shell','RB_'+key))
        add(room,x,y,group=key,block=True,tags=('RB_Detail',))
    add('Supper',-74,-110,group='Commons',block=True,tags=('RB_Hearth',))
    for x,y in [(-170,-66),(27,-35),(-89,-224),(30,-126)]:add('Stool',x,y,group='Commons',yaw=rng.randint(-20,29))
    add('Stores',-294,9,group='Pavilion',yaw=-17)
    add('OreCart',-682,81,group='Pavilion',s=1.23)
    add('Stores',400,-114,group='Awning',s=.92,yaw=23)
    add('Stores',735,-179,group='Awning',s=1.25,yaw=-26)
    add('Laundry',-104,-357,group='Pavilion',s=1.04,yaw=8)
    add('Rail',42,-529,group='Horizon',yaw=4)
    add('Rail',-324,-546,group='Horizon',yaw=-9)
    add('Rail',420,-493,group='Horizon',yaw=7)
    add('Shade',703,318,group='Market',yaw=-23)
    add('Stores',602,356,group='Market',s=1.15,yaw=12)
    add('Shade',-872,303,group='Market',s=1.15,yaw=11)
    add('Stores',-713,432,group='Market',yaw=-9)
    for i in range(26):
        x=rng.randint(-1250,1230);y=rng.randint(-85,460)
        add('Scree',x,y,group='Dust',s=rng.uniform(.6,1.1),yaw=rng.randint(-32,40))
    def sprite(name,x,y,scale):
        obj=spawn(world,u.PaperFlipbookActor,x,y,0,name.split('/')[-1],'Residents')
        part=obj.get_component_by_class(u.PaperFlipbookComponent)
        part.set_mobility(u.ComponentMobility.MOVABLE)
        flip=L.load_asset('/Game/Flipbooks/OverWorldNpcs/'+name)
        assert flip,name
        part.set_flipbook(flip)
        part.set_collision_profile_name('NoCollision')
        obj.set_actor_rotation(R(-17,0,0),True);obj.set_actor_scale3d(V(scale,scale,scale))
        origin,ext=obj.get_actor_bounds(False)
        obj.set_actor_location(V(x,y,ext.z-origin.z+2),False,True)
        log('cast',name,ext)
    sprite('Old_Man/right/OldManRightIdle',-181,-140,1.68)
    sprite('cult_woman/front/CultWomanFrontIdle',-151,-221,1.74)
    sprite('CultMan/Left/CultmanLeftIdle',30,-187,1.78)
    sprite('old_lady/front/OldLadyFrontIdle1',155,-272,1.56)
    # Set the northern limits before Road.py extends the trail south.
    for i,(x,y,sx,sy) in enumerate([(0,-558,26,.25),(0,480,26,.25),(-1190,0,.25,12),(1190,0,.25,12)]):
        a=add('TileLoess',x,y,100,'Route limits',(sx,sy,4.),block=True)
        a.set_actor_label('RC | Walk limit '+str(i));a.set_actor_hidden_in_game(True);a.static_mesh_component.set_visibility(False,True)
    a=spawn(world,u.PlayerStart,41,173,85,'Walk into the clearing','Arrival')
    a.set_actor_rotation(R(0,0,90),True)
    post=spawn(world,u.PostProcessVolume,0,0,640,'Late afternoon','Light')
    setp(post,unbound=True,priority=1.)
    opts=post.get_editor_property('settings')
    def tune(k,v):
        try:setp(opts,**{'override_'+k:True,k:v})
        except:log('optional post setting skipped',k)
    for k,v in [('auto_exposure_min_brightness',1.),('auto_exposure_max_brightness',1.),('auto_exposure_bias',0.),('bloom_intensity',1.),('bloom_threshold',-1.),('bloom_method',u.BloomMethod.BM_SOG),('vignette_intensity',.61),('motion_blur_amount',0.),('depth_of_field_focal_distance',970.),('depth_of_field_fstop',2.1),('depth_of_field_sensor_width',78.)]:tune(k,v)
    setp(post,settings=opts)
    runpy.run_path(str(Path(__file__).parent/"CampFinish.py"))["field_lens"](post)
    light_pass(world)
    finishing(world)
    runpy.run_path(str(Path(__file__).parent/'Boundary.py'))['boundary'](world)
    runpy.run_path(str(Path(__file__).parent/'Road.py'))['route'](world)
    runpy.run_path(str(Path(__file__).parent/'Outskirts.py'))['extend'](world)
    court=runpy.run_path(str(Path(__file__).parent/'North.py'))
    court['north'](world)
    court['furnish'](world)
    assert E.save_current_level()
    log('OVERLOOK SAVED')

def light_pass(world):
    aa=E.get_all_level_actors()
    assert not any(isinstance(a,u.DirectionalLight) for a in aa)
    for a in aa:
        a.modify()
        if isinstance(a,u.PlayerStart):
            a.set_actor_location(V(45,224,79),False,True)
        if isinstance(a,u.PaperFlipbookActor):
            p=a.get_actor_location()
            x,y=p.x,p.y
            if x==-181:x,y=-208,-122
            if x==-151:x,y=-125,-229
            if x==30:x,y=43,-185
            s=.84
            a.set_actor_scale3d(a.get_actor_scale3d()*s)
            a.set_actor_location(V(x,y,p.z*s),False,True)
        if a.get_actor_label()=='RC | Shade':
            q=a.get_actor_location()
            a.set_actor_location(V(887 if q.x>0 else -988,352,0),False,True)
        if a.get_actor_label()=='RC | Stores' and a.get_actor_location().x==602:
            a.set_actor_location(V(728,391,0),False,True)
    for i,(yaw,pitch,intensity) in enumerate([(-113,-28,3.05),(81,-39,1.73)]):
        sun=spawn(world,u.DirectionalLight,i*100,150,640,'Raking light '+str(i),'Light')
        c=sun.get_component_by_class(u.DirectionalLightComponent)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        sun.set_actor_rotation(R(0,pitch,yaw),True)
        setp(c,intensity=intensity,cast_shadows=False,light_color=u.Color(255,226,191,255) if not i else u.Color(196,212,255,255))
    torch=spawn(world,u.PointLight,-74,-90,108,'Cooking fire','Light')
    c=torch.get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    setp(c,intensity=94.,cast_shadows=False,attenuation_radius=256.,light_color=u.Color(255,148,56,255))
    log('light pass complete')


def finishing(world):
    i=0
    for a in E.get_all_level_actors():
        a.modify()
        k=a.get_actor_label()
        if isinstance(a,u.PlayerStart):
            a.set_actor_rotation(R(0,0,0),True)
        if k=='RC | Scree':
            i+=1
            p=a.get_actor_location()
            a.set_actor_scale3d(a.get_actor_scale3d()*.66)
            a.set_actor_location(V(p.x,p.y,-1.75 if i%3 else -1.),False,True)
        if k=='RC | Laundry':
            a.set_actor_location(V(-98,-428,1),False,True)
    log('Path dressing',i)




