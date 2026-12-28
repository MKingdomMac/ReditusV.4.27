"""Add the two foraging loops and transfer the camp's original container data."""
from pathlib import Path
import runpy,random,json,math
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Grid.py')).items() if not k.startswith('_')})
def inventory(world):
    u.SystemLibrary.execute_console_command(world,'Camp.Roots scan')
    data=Path(u.SystemLibrary.get_project_saved_directory()).resolve()/'HarvestItems.tsv'
    result={}
    for line in data.read_text(encoding='utf-8-sig').splitlines():
        name,key,val=line.split('\t',2)
        result.setdefault(name,{})[key]=val
    return result

def audit(world):
    source=json.loads((Path(__file__).parent/'LegacyLoot.json').read_text())
    data=inventory(world)
    seen=set()
    for a in E.get_all_level_actors():
        if not a.actor_has_tag('RC_Loot'):continue
        old,=[str(t)[7:] for t in a.get_editor_property('tags') if str(t).startswith('Legacy_')]
        assert old not in seen
        seen.add(old)
        assert a.get_class().get_path_name().split('.')[0]==source[old]['path']
        for k,v in source[old]['loot'].items():
            assert data[nm(a)][k]==v,(old,k,data[nm(a)][k],v)
    assert seen==set(source),(len(seen),set(source)-seen)
    log('matched all legacy loot entries',len(seen))

def extend(world):
    assert world.get_path_name().startswith(root+'/RediitCampOverlook.')
    stage=Path(u.SystemLibrary.get_project_saved_directory()).resolve()
    here=Path(__file__).parent
    rng=random.Random(527)
    actors=E.get_all_level_actors()
    roots=sorted([a for a in actors if a.actor_has_tag('RC_Harvest')],key=lambda a:a.get_actor_label())
    assert len(roots)==18 and not any(a.actor_has_tag('RC_Loot') for a in actors)
    def add(name,x,y,z=0,group='Lanes',s=1,yaw=0,block=False,tags=()):
        a=spawn(world,u.StaticMeshActor,x,y,z,name,group)
        a.set_actor_rotation(R(0,0,prop_yaw(name,yaw)),True)
        a.set_actor_scale3d(V(*s) if isinstance(s,tuple) else V(s,s,s))
        setp(a.static_mesh_component,static_mesh=mesh(name),override_materials=[])
        a.static_mesh_component.set_collision_profile_name('BlockAll' if block else 'NoCollision')
        a.set_actor_enable_collision(block)
        if tags:setp(a,tags=list(tags))
        return a

    cliff,=[a for a in actors if isinstance(a,u.TileMapTerrainActor)]
    cells={(p.x,p.y,p.z) for p in cliff.get_editor_property('occupied_blocks')}
    for i in range(-45,45):
        x=abs((i+.5)*100)
        for j in range(-8,52):
            edge=min(4130-x+59*math.sin(j*.56),4810-j*100+74*math.cos(i*.34),j*100+694)
            top=0 if edge>=0 else -1 if edge>=-115 else -2 if edge>=-209 else -3
            for k in range(-4,top+1):cells.add((i,j,k))
    cliff.modify()
    (stage/'CampLayout.txt').write_text('grid '+nm(cliff)+' '+' '.join('%d %d %d 1'%p for p in sorted(cells)))
    u.SystemLibrary.execute_console_command(world,'Camp.Layout apply')
    assert len(cliff.get_editor_property('occupied_blocks'))==len(cells)
    log('outer track',len(cells))
    for i,(x,y,sx,sy) in enumerate([(0,-558,82,.25),(0,4620,82,.25),(-3960,2000,.25,54),(3960,2000,.25,54)]):
        a,=[a for a in actors if a.get_actor_label()=='RC | Walk limit '+str(i)]
        a.modify()
        a.set_actor_location(V(x,y,100),False,True)
        a.set_actor_scale3d(V(sx,sy,4))
    for a in actors:
        label=a.get_actor_label()
        if label=='RC | TileLoess' and 'Route limits' in str(a.get_folder_path()):
            assert E.destroy_actor(a)
        elif 'woodland' in label:
            a.modify()
            a.set_actor_scale3d(V(4,1,3))
        elif label in ('RC | Barrel_01','RC | Market_Fruitbox_01','RC | Market_Fruitbox_02'):
            a.modify()
            orig=a.get_actor_bounds(False)[0]
            a.set_actor_rotation(R(0,0,90),True)
            a.set_actor_location(a.get_actor_location()+orig-a.get_actor_bounds(False)[0],False,True)
        elif label=='RC | CultManFrontIdle':
            a.modify()
            a.set_actor_location(a.get_actor_location()+V(0,0,42),False,True)
    # Distant sand below the edge of the editable plateau, visible on wider displays.
    floor=add('TileLoess',0,2400,-405,'Horizon',(286.,107.,1.))
    floor.static_mesh_component.set_material(0,L.load_asset(root+'/Art/M_RC2_Dunes'))
    floor.set_actor_label('RC | Low distant dunes')
    cls=L.load_blueprint_class('/Game/StaticMeshes/AdvancedPuzzleConstructor/BluePrints/BP_LaserSimpleWall')
    for side in (-1,1):
        line=u.SilkBuilder.place(world,cls,V(3200*side-1600,-583,-126),R(0,90,-90))
        line.set_actor_label('RC | Laser continuation '+str(side))
        line.set_folder_path('Overlook/Perimeter')
        setp(line,Length=3200.,tags=list(line.get_editor_property('tags'))+['RC_Extension'])
        line.set_actor_enable_collision(False)
        for i in range(5,13):
            add('FencePost',side*i*400,-583,group='Perimeter',tags=('RC_Flank',))
    for x,y,power in [(1125,1810,750.),(1530,1870,1150.),(-1180,1690,465.),(-664,1690,310.)]:
        a=spawn(world,u.PointLight,x,y,195,'Reflected light','Light')
        c=a.get_component_by_class(u.PointLightComponent)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        setp(c,intensity=power,cast_shadows=False,attenuation_radius=506.,light_color=u.Color(255,212,162,255))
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


    # Canvas supply stops, cart tracks, and long stretches of bare ground.
    for s in (-1,1):
        for x,y,yaw in [(2440,1085,14),(3440,2714,-16),(1860,3890,6)]:
            add('Shade',s*x,y,group='Waysides',s=1.12,yaw=yaw*s)
            add('Stores',s*(x-94),y+50,group='Waysides',yaw=-s*9)
            prop('Barrel_5',s*(x-94)-61,y+58)
            prop('Barrel_5',s*(x+92),y+48)
            add('TrailLamp',s*(x+194),y+56,group='Waysides',yaw=12*s)
        for x,y in [(3032,556),(3650,2306),(2120,2872),(3203,3741),(2820,4350),(1740,370)]:
            add('Rail',s*x,y,group='Waysides',yaw=rng.randint(-27,34))
        for x,y in [(2027,1804),(3221,1712),(2541,3730),(290,4010),(3150,975)]:
            add('TrailLamp',s*x,y,group='Waysides',yaw=rng.randint(-24,27))
        for x,y in [(2260,279),(3600,1490),(3053,3471),(3166,4045),(1211,3999)]:
            add('OreCart',s*x,y,group='Waysides',yaw=rng.randint(-55,55),s=1.16)
    add('OreCart',-2320,3030,group='Waysides')
    add('OreCart',2380,3261,group='Waysides')
    add('Laundry',-1940,1430,group='Waysides',yaw=-7)
    add('Supper',2288,3035,group='Waysides')
    for x,y in [(2208,3022),(2371,3059),(2267,3111)]:
        add('Stool',x,y,group='Waysides')
    foliage=['T_HeremusFoliage1_Mesh_17','T_HeremusFoliage2_Mesh2_74','T_HeremusFoliage4_Mesh4_68',
             'T_HeremusFoliage4_Mesh6_14','T_HeremusFoliage4_Mesh9_59','T_HeremusFoliage4_Mesh5_71']
    for side in (-1,1):
        for i in range(44):
            y=rng.randint(-404,4540)
            x=rng.choice([rng.randint(3720,4080),rng.randint(1990,2790),rng.randint(3200,3850)])
            if -280<y<0:x=rng.randint(1480,3900)
            for j in range(1+i%3):
                k=rng.randrange(6)
                prop(foliage[k],side*(x-41*j),y+12*j,.29 if k==4 else rng.uniform(.84,1.42),z=-3,group='Heremus foliage')
        for i in range(64):
            add('Scree',side*rng.randint(1930,3900),rng.randint(-415,4490),-1.39,'Dust',rng.uniform(.42,1.23),rng.randint(-34,68))
        for y in range(806,4100,191):
            x=2910+196*math.sin(y*.0025)+104*math.cos(y*.0053)
            add('Track'+str(rng.randrange(3)),side*(x+rng.randint(-105,105)),y,-.37,'Trail',.91,rng.randint(40,119))
        for i in range(12):
            x=side*rng.randint(50,2900)
            add('Track'+str(i%3),x,4330+101*math.sin(x*.0034)+rng.randint(-61,70),-.44,'Trail',.85,rng.randrange(-19,22))

    db=json.loads((here/'LegacyLoot.json').read_text())
    targets={}
    def link(a,n):
        a.modify()
        setp(a,tags=list(a.get_editor_property('tags'))+['RC_Loot','Legacy_'+n])
        targets[a]=n
    def place(n,p,z,category):
        a=spawn(world,L.load_blueprint_class(db[n]['path']),p[0],p[1],z,db[n]['label'],'Treasure/'+category)
        link(a,n)
        return a
    sites={'BP_Chest10_2':(-3518,265),'BP_Chest11':(-3470,3474),'BP_Chest12_2':(2295,875),
           'BP_Chest13_0':(1965,2766),'BP_Chest14_6':(-2733,3888),'BP_Chest2_2':(3522,3126),
           'BP_Chest3_5':(-983,578),'BP_Chest4_11':(1312,1442),'BP_Chest5_14':(-1837,1651),
           'BP_Chest6':(3177,1841),'BP_Chest7_2':(387,3750),'BP_Chest8_5':(3235,200),
           'BP_Chest9_8':(-2448,2790),'BP_Chest_2':(-2036,3830),'BP_Chest15_5':(-2182,670),
           'BP_ChestLocked2_2':(3630,4267)}
    for n,p in sites.items():place(n,p,34,'Chests')
    jars=[(-246,62),(697,-49),(-455,1060),(818,1151),(-1520,2948),(-365,2852),(855,3014),(1708,2883)]
    jar_names=['BP_LootContainerJar_2','BP_LootContainerJar3','BP_LootContainerJar4','BP_LootContainerJar6_6',
               'BP_LootContainerJar7','BP_LootContainerJar9_12','BP_LootContainerJar12','BP_LootContainerJar17_2']
    for n,p in zip(jar_names,jars):place(n,p,44,'Jars')
    pure=[n for n,v in db.items() if n.startswith('BP_RandomFind') and 'BlackRoot' in v['loot']['MiscItemsLoot'] and not v['loot']['gold'] and not 'RowName' in v['loot']['RecipeLoot']]
    assert len(pure)==69
    for i,a in enumerate(roots):link(a,pure[i])
    # Keep a clear gap around each collection sphere and avoid landing directly on track centres.
    extra=[(-2570,1199),(3395,949)]
    blocked=list(sites.values())+jars+extra[:]
    for a in E.get_all_level_actors():
        if a.get_actor_label() in ('RC | Rail','RC | Shade','RC | OreCart','RC | TrailLamp','RC | Stores','RC | Laundry','RC | Supper'):
            p=a.get_actor_location()
            blocked.append((p.x,p.y))
    for s in (-1,1):
        for i in range(21):
            for attempt in range(1800):
                x=s*rng.randint(1950,3810)
                y=rng.randint(-346,3920)
                if abs(y-2040)<156 or abs(abs(x)-(2910+196*math.sin(y*.0025)+104*math.cos(y*.0053)))<108:continue
                if all(math.hypot(x-p,y-q)>353 for p,q in extra) and all(math.hypot(x-p,y-q)>201 for p,q in blocked):break
            else:raise RuntimeError('no safe space')
            extra.append((x,y))
    extra.extend([(-3290,4489),(-2123,4155),(-1450,4460),(-889,3894),(-294,4500),(688,4024),(1430,4143),(2250,4472),(3035,4066)])
    assert len(extra)==53
    for i,(n,p) in enumerate(zip(['BP_RandomFind_2','BP_RandomFind2']+pure[len(roots):],extra)):
        a=place(n,p,23,'Gathering')
        a.set_folder_path('Overlook/Gathering')
        a.set_actor_label('RC | Exposed root %02d'%(i+19))
        setp(a,tags=list(a.get_editor_property('tags'))+['RC_Harvest','RC_Root'+str((i+2)%4+1)])
    # The recipe-only find is tucked beside a stack of supplies.
    place('BP_RandomFind24_4',(-3380,2822),28,'Hidden')
    original=inventory(world)
    entries=[]
    for actor,n in targets.items():
        name=nm(actor)
        for k,v in db[n]['loot'].items():
            if original[name][k]!=v:
                assert v and 'PersistentLevel' not in v
                entries.append(name+'\t'+k+'\t'+v)
        if n.startswith('BP_RandomFind'):
            entries.append(name+'\tDontDestroy\tFalse')
    log('applying loot',len(entries),len(targets))
    (stage/'HarvestApply.tsv').write_text('\n'.join(entries),encoding='utf8')
    for cmd in ['Camp.Roots apply','Camp.Seed']:
        u.SystemLibrary.execute_console_command(world,cmd)
    audit(world)


