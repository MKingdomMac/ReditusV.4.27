"""Extend the native tile map south, with the market to the west and the water supply east."""
from pathlib import Path
import runpy, math, random, json
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Grid.py')).items() if not k.startswith('_')})

def route(world):
    assert world.get_path_name().startswith(root+'/RediitCampOverlook.')
    stage=Path(u.SystemLibrary.get_project_saved_directory()).resolve()
    here=Path(__file__).parent
    rng=random.Random(163)
    actors=E.get_all_level_actors()
    assert not any(a.actor_has_tag('RC_Harvest') for a in actors)
    def add(name,x,y,z=0,group='Lanes',s=1,yaw=0,block=False,tags=()):
        a=spawn(world,u.StaticMeshActor,x,y,z,name,group)
        a.set_actor_rotation(R(0,0,prop_yaw(name,yaw)),True)
        a.set_actor_scale3d(V(*s) if isinstance(s,tuple) else V(s,s,s))
        setp(a.static_mesh_component,static_mesh=mesh(name),override_materials=[])
        a.static_mesh_component.set_collision_profile_name('BlockAll' if block else 'NoCollision')
        a.set_actor_enable_collision(block)
        if tags:setp(a,tags=list(tags))
        return a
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

    cliff,=[a for a in actors if isinstance(a,u.TileMapTerrainActor)]
    cells={(p.x,p.y,p.z) for p in cliff.get_editor_property('occupied_blocks')}
    for i in range(-23,23):
        x=abs((i+.5)*100)
        for j in range(3,46):
            edge=min(1890-x+46*math.sin(j*.68),3920-j*100+60*math.cos(i*.7))
            top=0 if edge>=0 else -1 if edge>=-98 else -2 if edge>=-187 else -3
            for k in range(-4,top+1):cells.add((i,j,k))
    cliff.modify()
    (stage/'CampLayout.txt').write_text('grid '+nm(cliff)+' '+' '.join('%d %d %d 1'%p for p in sorted(cells)))
    u.SystemLibrary.execute_console_command(world,'Camp.Layout apply')
    assert len(cliff.get_editor_property('occupied_blocks'))==len(cells)
    log('route tiles',len(cells))
    for i,(x,y,sx,sy) in enumerate([(0,3650,37,.25),(-1770,2020,.25,36),(1770,2020,.25,36)],1):
        a,=[a for a in actors if a.get_actor_label()=='RC | Walk limit '+str(i)]
        a.modify()
        a.set_actor_location(V(x,y,100),False,True)
        a.set_actor_scale3d(V(sx,sy,4))
    def stop(x,y,sx,sy):
        a=add('TileLoess',x,y,100,'Route limits',(sx,sy,4.),block=True)
        a.set_actor_hidden_in_game(True)
        a.static_mesh_component.set_visibility(False,True)
    for side in (-1,1):
        stop(1190*side,-180,.25,10.)
        stop(1480*side,310,6.,.25)
    log('walk limits extended')

    # Keep legacy materials, pivots and sprite orientation. Only the placement changes.
    legacy=json.loads((here/'LegacyProps.json').read_text(encoding='utf-8-sig'))
    def prop(name,x,y,size=1,z=-1,yaw=0,group='Supplies',asset=None,block=False):
        old=legacy[name] if asset is None else None
        a=spawn(world,u.StaticMeshActor,x,y,z,name,group)
        if old:
            _,angles,scale=old['tf']
            a.set_actor_rotation(R(*angles),True)
            a.set_actor_scale3d(V(*scale)*size)
        else:
            a.set_actor_rotation(R(0,0,yaw),True)
            a.set_actor_scale3d(V(size,size,size))
        model=L.load_asset(old['path'] if old else asset)
        assert model,name
        mats=[L.load_asset(p) if p else None for p in old['mat']] if old else []
        setp(a.static_mesh_component,static_mesh=model,override_materials=mats)
        a.static_mesh_component.set_collision_profile_name('BlockAll' if block else 'NoCollision')
        a.set_actor_enable_collision(block)
        origin,ext=a.get_actor_bounds(False)
        a.set_actor_location(a.get_actor_location()+V(x-origin.x,y-origin.y,z+ext.z-origin.z),False,True)
        return a

    for x,y,tent in [(-630,1050,'IndigoShelterOchre'),(660,1110,'IndigoShelter'),
                     (-1340,2900,'SunPavilionPine'),(-520,2810,'IndigoShelter'),
                     (1020,2980,'SunPavilion'),(1570,2860,'IndigoShelterOchre')]:
        large=tent.startswith('Sun')
        key='Pavilion' if large else 'Awning'
        folder='Homes/'+str(x)
        add(tent,x,y,group=folder,tags=('RB_Shell','RB_'+key))
        add('SunRoom' if large else 'MineRoom',x,y,group=folder,block=True,tags=('RB_Detail',))
    for x,y in [(-818,1073),(495,1135),(-1165,2922),(-681,2887),(1249,3004),(1481,2922),(-1439,1694),(1542,1870)]:
        add('Stores',x,y,group='Supplies',yaw=rng.randint(-23,18),s=.87)
    for a in E.get_all_level_actors():
        if a.get_actor_label()=='RC | Stores':
            p=a.get_actor_location()
            prop('Barrel_5',p.x-58,p.y+8,.98)
    for x,y in [(-208,398),(244,478),(229,1061),(-590,1457),(643,1505),(-1583,1805),
                (1560,2070),(-231,2248),(193,2555),(-1017,3000),(1358,3114),(-217,3139)]:
        add('TrailLamp',x,y,group='Trail',yaw=rng.randint(-15,17))
    add('Sign',-182,1117,group='Trail')
    add('Laundry',-1182,863,group='Homes',yaw=8)
    add('Laundry',-910,2654,group='Homes',s=.74,yaw=-15)
    add('Laundry',474,2736,group='Homes',s=.91,yaw=14)
    add('OreCart',-1480,1050,group='Trade')
    add('OreCart',-1580,2188,group='Trade',s=1.2)
    add('Supper',-810,3140,group='Homes')
    for x,y in [(-920,3111),(-750,3058),(-719,3189)]:
        add('Stool',x,y,group='Homes',yaw=rng.randint(-17,22))

    pixel='/Game/StaticMeshes/PrologueMeshes/HD2D3DPixelArtMeshes/Update2/Objects/SM_'
    for i,(x,y) in enumerate([(-1530,1510),(-1180,1495),(-810,1430)]):
        add('Stall'+str(i),x,y,group='Trade',block=True)
        for j in range(2):
            k='Market_Fruitbox_0'+str(1+(i+j)%2)
            prop(k,x-37+70*j,y+25,.76,z=76,yaw=-90,group='Trade',asset=pixel+k)
    for x,y in [(-1351,1588),(-1002,1545),(-665,1521)]:
        prop('Barrel_01',x,y,.72,yaw=-90,group='Trade',asset=pixel+'Barrel_01')
    prop('SM_Well_2',1200,1660,z=-21,group='Water',block=True)
    prop('Cistern',1602,1602,.48,group='Water',asset='/Game/StaticMeshes/Heremus_SM/MeshyAI/WaterBarrel/Meshy_AI_WaterTower_0804160723_texture',block=True)
    add('WaterMain',1405,1600,group='Water')
    for x,y in [(1035,1657),(985,1701),(1492,1807),(1551,1780),(-1560,1708),(-972,1496)]:
        prop('Barrel_5',x,y)
    sprite('CultMan/Front/CultManFrontIdle',-1169,1462,1.41)
    sprite('cult_woman/left/CultWomanLeftIdle',-941,1727,1.51)
    sprite('Old_Man/right/OldManRightIdle',-1275,1744,1.45)
    sprite('Children/GirlChild1/Front/GirlChildFrontIdle',1090,1763,1.4)
    sprite('old_lady/front/OldLadyFrontIdle1',1420,1684,1.38)
    sprite('Old_Man/left/OldManLeftIdle',1624,1754,1.49)
    sprite('Dog/Dog1/Left/DogLeftIdle',352,1118,1.41)
    sprite('Children/BoyChild1/Right/BoyChildRightIdle1',-931,3066,1.42)
    sprite('cult_woman/front/CultWomanFrontIdle',1331,2943,1.43)

    # Keep the bare earth readable. These are the meshes and overrides from RediitCamp.
    foliage=['T_HeremusFoliage1_Mesh_17','T_HeremusFoliage2_Mesh2_74','T_HeremusFoliage4_Mesh4_68',
             'T_HeremusFoliage4_Mesh6_14','T_HeremusFoliage4_Mesh9_59','T_HeremusFoliage4_Mesh5_71']
    for n,(x,y) in enumerate([(-832,-67),(788,-100),(-478,341),(479,315),(-301,652),(375,853),
                          (-930,1073),(952,1218),(-376,1037),(-1097,1243),(1452,1170),(-1603,1312),
                          (799,1593),(-503,1764),(1742,1822),(501,1888),(-1476,2338),(-701,2284),
                          (237,2013),(1494,2329),(-247,2498),(652,2508),(-768,2718),(361,2863),
                          (-1587,3046),(1364,3046),(850,3176),(492,3447),(-699,3475),(-1215,3430)]):
        for j in range(1+(n%3!=1)):
            k=(n*5+j*3)%len(foliage)
            size=.232 if k==4 else rng.uniform(.72,1.14)
            prop(foliage[k],x-45*j,y+14*j,size,z=-3,group='Heremus foliage')
    for i in range(91):
        x,y=rng.randint(-1725,1710),rng.randint(490,3600)
        add('Scree',x,y,-1.52,'Dust',rng.uniform(.46,.85),rng.randint(-55,45))
    for i,y in enumerate(range(344,3410,120)):
        x=24+51*math.sin(.0064*y)
        add('Track'+str(i%3),x+rng.choice([-1,1])*rng.randrange(40,125),y,-.44,'Trail',rng.uniform(.51,.94),rng.randrange(50,121))
    for side in (-1,1):
        for i in range(7):
            x=side*(259+i*114)
            add('Track'+str(i%3),x,1110+.95*abs(x)+rng.randint(-68,70),-.47,'Trail',.78,side*42)
        for y in [2040,3240]:
            for i in range(6):
                add('Track'+str(i%3),side*(265+i*195),y+rng.randint(-82,78),-.44,'Trail',.72,rng.randrange(-16,23))

    # Exposed roots are owned by the loot actor, including when picked up.
    finds=[(183,701),(-370,423),(-320,1285),(331,1448),(-558,1890),(675,1937),
           (-1493,1983),(1430,2179),(1065,1070),(-1160,1032),(-216,1886),
           (288,2334),(-879,2370),(-268,3074),(523,3018),(1633,3162),
           (-1124,3465),(347,3403)]
    prefab=L.load_blueprint_class('/Game/TurnBasedJRPGTemplate/Blueprints/Interactables/BP_RandomFind')
    assert prefab
    template=(here/'BlackRoot.txt').read_text(encoding='utf-8-sig').strip()
    tasks=[]
    for i,(x,y) in enumerate(finds):
        a=spawn(world,prefab,x,y,23,'Exposed root %02d'%(i+1),'Gathering')
        setp(a,tags=list(a.get_editor_property('tags'))+['RC_Harvest','RC_Root'+str(i%4+1)])
        tasks.append(nm(a)+'\tMiscItemsLoot\t'+template)
    (stage/'HarvestApply.tsv').write_text('\n'.join(tasks),encoding='utf8')
    for cmd in ['Camp.Roots apply','Camp.Seed','Camp.Roots scan']:
        u.SystemLibrary.execute_console_command(world,cmd)
    check=set((stage/'HarvestItems.tsv').read_text(encoding='utf-8-sig').splitlines())
    assert all(t in check for t in tasks),list(set(tasks)-check)[:1]
    log('loot verified',len(tasks))


