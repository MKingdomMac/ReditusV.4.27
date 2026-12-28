"""The north court in RediitCampOverlook. Coordinates in cm, -Y is north."""
from pathlib import Path
import runpy,math,random
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Grid.py')).items() if not k.startswith('_')})
def tower_shelf(i,j):
    # Extend the plateau under the square keep and its external scaffold.
    if -23<=j<=-15 and 12<=i<=22:return 2
    if -20<=j<=-13 and 11<=i<=21:return 2
    if -22<=j<=-14 and 10<=i<=23:return 1
    if -14<=j<=-12 and 12<=i<=22:return 1
    return 0

def north(world):
    assert world.get_path_name().startswith(root+'/RediitCampOverlook.')
    actors=E.get_all_level_actors()
    assert not any(a.actor_has_tag('RC_Priory') for a in actors)
    tile,=[a for a in actors if isinstance(a,u.TileMapTerrainActor)]
    cells={(p.x,p.y,p.z):1 for p in tile.get_editor_property('occupied_blocks')}
    tile.modify()
    defs=list(tile.get_editor_property('tile_palette'))
    assert len(defs)==1
    for j in (0,1):
        key='SM_TileMapV4Stair_N02_S%02d_A337_MD9654CDA'%j
        stairs=L.load_asset('/Game/TileMapGenerated/'+key)
        assert stairs,key
        defs.append(setp(u.TileMapTileDefinition(),mesh=stairs,tile_name=key,auto_shape=u.TileMapAutoShape.STAIR))
    setp(tile,tile_palette=defs)
    # Two runs, each three cells across. Rows -9 and -12 are the landings.
    for i in range(-45,45):
        for j in range(-27,-4):
            x=(i+.5)*100
            edge=min(4130-abs(x)+59*math.sin(j*.56),j*100+2510)
            top=0 if edge>=0 else -1 if edge>=-115 else -2 if edge>=-209 else -3
            r=((x-1650)/712)**2+(((j+.5)*100+1500)/740)**2
            if r<1.0+.12*math.cos(i*2.4+j):top=1
            if r<.565+.074*math.sin(j*2+i*.8):top=2
            if 14<=i<=18 and -20<=j<=-12: top=2
            if 14<=i<=18 and -11<=j<=-7:top=1
            if 15<=i<=17 and -11<=j<=-10:top=2
            if 15<=i<=17 and j>=-6:top=0
            for k in range(-4,max(top,tower_shelf(i,j))+1):cells[(i,j,k)]=1
    for i in (15,16,17):
        for z,start in [(1,-7),(2,-10)]:
            for seg in (0,1):cells[(i,start-seg,z)]=2+seg
    p=Path(u.SystemLibrary.get_project_saved_directory()).resolve()/'CampLayout.txt'
    p.write_text('northgrid '+nm(tile)+' '+' '.join('%d %d %d %d'%(*k,v) for k,v in sorted(cells.items())))
    u.SystemLibrary.execute_console_command(world,'Camp.Layout apply')
    cnt=len(tile.get_editor_property('occupied_blocks'))
    log('plateau',cnt)
    assert cnt==len(cells)
    removed=[]
    def move(a,p):
        a.modify()
        a.set_actor_location(p,False,True)
    for a in actors:
        k=a.get_actor_label()
        p=a.get_actor_location()
        if isinstance(a,u.StaticMeshActor) and nm(a.static_mesh_component.get_editor_property('static_mesh')) in ['SM_RC2_TrailLamp','SM_RC2_Sign']:
            removed.append(k)
            assert E.destroy_actor(a)
        elif k=='RC | Walk limit 0':
            move(a,V(0,-2358,100))
        elif k in ['RC | Walk limit 2','RC | Walk limit 3']:
            move(a,V(p.x,1130,100))
            a.set_actor_scale3d(V(.25,72.,4))
        elif a.actor_has_tag('RC_Post') or a.actor_has_tag('RC_Flank') or a.actor_has_tag('RC_Perimeter') or a.actor_has_tag('RC_Extension'):
            move(a,V(p.x,-2383,p.z))
        elif 'woodland' in k:
            move(a,V(0,-3220,0))
            a.set_actor_scale3d(V(2,1,2.5))
        elif k=='RC | Laundry' and p.y<0:move(a,V(-1034,-480,1))
    log('freestanding lamps and signs removed',len(removed))
    runpy.run_path(str(Path(__file__).parent/'Outskirts.py'))['audit'](world)

def furnish(world):
    assert world.get_path_name().startswith(root+'/RediitCampOverlook.')
    aa=E.get_all_level_actors()
    assert not any(a.actor_has_tag('RC_Priory') for a in aa)
    rng=random.Random(1691)
    def build(key,x,y,z=0,group='Rose garden',block=True,rot=0,size=1):
        a=spawn(world,u.StaticMeshActor,x,y,z,key,'North/'+group)
        a.set_actor_scale3d(V(size,size,size))
        a.set_actor_rotation(R(0,0,prop_yaw(key,rot)),True)
        setp(a.static_mesh_component,static_mesh=mesh(key),override_materials=[])
        a.static_mesh_component.set_collision_profile_name('BlockAll' if block else 'NoCollision')
        a.set_actor_enable_collision(block)
        return a
    def plume(x,y,z,kind,scale,tag):
        a=spawn(world,u.Emitter,x,y,z,tag+' '+kind,'Outdoor fires')
        c=a.get_component_by_class(u.ParticleSystemComponent)
        template=L.load_asset('/Game/Particles/P_'+kind)
        assert template,kind
        c.set_template(template)
        a.set_actor_scale3d(V(scale,scale,scale))
        setp(a,tags=['RC_Plume','RC_'+kind])
        log('emitter',nm(a),nm(c.get_editor_property('template')),scale)
    house=build('PriestHouse',0,-1660,group='Priest')
    house.set_actor_label('RC | High Priest residence')
    setp(house,tags=['RC_Priory'])
    for key in ('GreatTower','GreatPortal','GreatScaffold'):
        tower=build(key,1650,-1583,200,'Lookout')
        if key in ('GreatTower','GreatScaffold'):
            tower.static_mesh_component.set_collision_response_to_channel(u.CollisionChannel.ECC_CAMERA,u.CollisionResponseType.ECR_IGNORE)
        setp(tower,tags=['RC_Watch'] if key=='GreatTower' else ['RC_'+key])
    goldChest,=[a for a in aa if a.actor_has_tag('Legacy_BP_Chest7_2')]
    goldChest.modify()
    goldChest.set_actor_location(V(1510,-1994,1538),False,True)
    build('StepRail',1650,-600,0,'Lookout',False)
    well=build('CourtWell',0,-1025)
    well.set_actor_label('RC | Garden well')
    setp(well,tags=['RC_Well'])
    runpy.run_path(str(Path(__file__).parent/'Woodland.py'))['plant'](world)
    for s in [-1,1]:
        build('ShortWall',s*598,-757.5,rot=90)
        for y in [-973,-1219,-1465]:
            build('CourtWall',s*598,y,rot=90)
        build('CourtWall',s*479,-665)
        build('ShortWall',s*263.5,-665)
        build('ShortWall',s*509,-1590)
        for i,y in enumerate([-1270,-806]):
            build('Roses'+str(int((s+1)/2)^i),s*394,y,rot=0)
        build('CourtBench',s*341,-1092,rot=90*s)
        build('Roses'+str(int((1-s)/2)),s*305,-1492,rot=-s*8,size=.76)
        build('Rail',1650+s*235,-1330,200,'Lookout',False,90,.79)
    # Fired clay cooking circles from the common camp. Keep the original post-process anchor.
    cookfires=[a for a in aa if isinstance(a,u.StaticMeshActor) and nm(a.static_mesh_component.get_editor_property('static_mesh'))=='SM_RC2_Supper']
    assert len(cookfires)==3
    for i,a in enumerate(cookfires):
        a.modify()
        a.static_mesh_component.modify()
        setp(a.static_mesh_component,static_mesh=mesh('Cookfire'))
        p=a.get_actor_location()
        plume(p.x,p.y+6,p.z+8,'Fire',.39,'Hearth '+str(i+1))
        plume(p.x,p.y-4,p.z+51,'Smoke',.325,'Hearth '+str(i+1))
    plume(-387,-2076,476,'Smoke',.61,'Priest chimney')
    # Frame the approach with the camp's original dead scrub on the wasteland side.
    legacy=json.loads((Path(__file__).parent/'LegacyProps.json').read_text(encoding='utf-8-sig'))
    plants=['T_HeremusFoliage1_Mesh_17','T_HeremusFoliage2_Mesh2_74','T_HeremusFoliage4_Mesh4_68','T_HeremusFoliage4_Mesh6_14','T_HeremusFoliage4_Mesh9_59']
    for i in range(130):
        x,y=rng.randrange(-3960,3960),rng.randrange(-2290,-700)
        if -710<x<727 or (910<x<2450 and -2250<y<-585): continue
        if i%3:build('Scree',x,y,-1.7,'Dust',False,rng.randint(-35,39),rng.uniform(.55,1.16))
        if i%4==0:continue
        for j in range(i%3+1):
            v=plants[(i+2*j)%len(plants)]
            t=legacy[v]
            a=spawn(world,u.StaticMeshActor,x,y,0,v,'Heremus foliage')
            a.set_actor_rotation(R(*t['tf'][1]),True)
            a.set_actor_scale3d(V(*t['tf'][2])*(rng.uniform(.18,.32) if v==plants[4] else rng.uniform(.65,1.35)))
            setp(a.static_mesh_component,static_mesh=L.load_asset(t['path']),override_materials=[L.load_asset(m) for m in t['mat']])
            a.static_mesh_component.set_collision_profile_name('NoCollision')
            a.set_actor_enable_collision(False)
            org,ex=a.get_actor_bounds(False)
            a.set_actor_location(a.get_actor_location()+V(x+35*j-org.x,y+11*j-org.y,ex.z-org.z-3),False,True)
    for x,y in [(-806,-1041),(-939,-1374),(826,-1450),(-722,-1765),(911,-882),(852,-2125),(-1305,-2072),(2504,-1091)]:
        build('OreCart' if y==-1765 else 'Scree',x,y,-1,'Dust',False,rng.randint(-22,24))
    for i in range(16):
        build('Track'+str(i%3),139+86*i,-567+rng.randint(-27,26),-.55,'Approach',False,rng.randint(-27,20),rng.uniform(.4,.85))
    E.set_level_viewport_camera_info(V(970,1250,1515),R(0,-15,-90))
    runpy.run_path(str(Path(__file__).parent/'WestLane.py'))['west'](world)
    log('dressed')
