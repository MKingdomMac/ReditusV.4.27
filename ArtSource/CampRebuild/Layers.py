import unreal as u, math,random,json
from pathlib import Path
E,L=u.EditorLevelLibrary,u.EditorAssetLibrary
V,R=u.Vector,u.Rotator
root='/Game/CampRebuild'
def nm(a):return a.get_name()
def log(*args):u.log('OBSERV '+' '.join(str(a) for a in args))
def mesh(name):
 m=L.load_asset(root+'/Art/SM_RB_'+name)
 assert m,name
 return m
def setp(a,**kw):
 for k,v in kw.items():a.set_editor_property(k,v)
 return a
def spawn(world,cls,x,y,z,label,folder):
 a=u.SilkBuilder.place(world,cls,V(x,y,z),R())
 a.set_actor_label('RB | '+label)
 a.set_folder_path('Rebuild/'+folder)
 return a
def layers(world,sets):
 entries=[]
 for label,x,y,z,collide,cells in sets:
  a=spawn(world,u.TileMapTerrainActor,x,y,z,label,'Tile Map')
  palette=list(dict.fromkeys(cells.values()))
  defs=[setp(u.TileMapTileDefinition(),mesh=mesh('Tile'+n),tile_name=n) for n in palette]
  setp(a,grid_size=100.,block_mesh=mesh('Tile'+palette[0]),tile_palette=defs,generate_collision=collide,use_continuous_terrain_prototype=False,default_terrain_material=None)
  entries.append(('grid '+nm(a)+' '+ ' '.join('%d %d %d %d'%(i,j,h,1+palette.index(n)) for (i,j,h),n in cells.items()),a,len(cells)))
 (Path(u.SystemLibrary.get_project_saved_directory()).resolve()/'CampLayout.txt').write_text('\n'.join(s for s,a,n in entries))
 u.SystemLibrary.execute_console_command(world,'Camp.Layout apply')
 for s,a,n in entries:
  cnt=len(a.get_editor_property('occupied_blocks'))
  log(a.get_actor_label(),cnt,a.get_actor_bounds(False))
  assert cnt==n,(cnt,n)
def build(world):
    assert world.get_path_name().startswith(root+'/NewRediitCampV2.')
    rng=random.Random(310)
    aa={nm(a):a for a in E.get_all_level_actors()}
    assert 'RCTraderoads' in aa and not any(a.actor_has_tag('RB_Shell') for a in aa.values())
    def at(a):return a.get_actor_location().to_tuple()
    def move(a,x,y,z):
        a.modify();a.set_actor_location(V(x,y,z),False,True)
    def prop(name,x,y,z=-343,folder='Town',label=None,actor=None,rot=0,collision=True,tags=(),scale=(1,1,1)):
        a=actor or spawn(world,u.StaticMeshActor,x,y,z,label or name,folder)
        a.modify()
        if actor is None:a.set_actor_label('RB | '+(label or name))
        a.set_folder_path('Rebuild/'+folder)
        a.set_actor_location_and_rotation(V(x,y,z),R(0,0,rot),False,True)
        a.set_actor_scale3d(V(*scale))
        comp=a.static_mesh_component
        comp.modify()
        setp(comp,static_mesh=mesh(name),override_materials=[])
        comp.set_collision_profile_name('BlockAll' if collision else 'NoCollision')
        a.set_actor_enable_collision(collision)
        setp(a,tags=list(a.get_editor_property('tags'))+list(tags))
        return a
    def retire(a):
        # Keep original actor identities for references from the Level Blueprint.
        a.modify()
        a.set_folder_path('Rebuild/Legacy references')
        a.set_actor_hidden_in_game(True);a.set_actor_enable_collision(False)
        if isinstance(a,u.StaticMeshActor):
            setp(a.static_mesh_component,static_mesh=None,override_materials=[])
        else:
            for c in a.get_components_by_class(u.PrimitiveComponent):
                c.set_visibility(False,True)
    # Clear the former ground treatment before generating the new tile layers.
    for k in ['RCTraderoads','RCLowterracewalls']:
        assert E.destroy_actor(aa.pop(k))
    for k,a in aa.items():
        if k in ['RCKettle','House4_2','SM_House_03_45','SM_House_4','SM_House_5','SM_HouseAddon_Side_01_11','SM_HouseAddon_Window_14','SM_HouseAddon_Window_16','SM_HouseAddon_Window_17','SM_Logcabin_Floor5','SM_Ruins_3_B3','RCArch_24','Rose1_34','grassingarden2_9','Blocktheplayer26_2','BlockingVolume_1','BlockingVolume6_4','BlockingVolume7','BlockingVolume4_6','SM_Big_Barrel_5','SM_Ruins_3_B13','SM_Ruins_3_B23_95'] or k.startswith('SM_Roof_Half_Flatten'):
            retire(a)
        elif a.get_class().get_name()=='Pipe_C' and at(a)[0]>24000:retire(a)
    # Move residents, beds, light, trigger pair, loot and their parent actors with the tent.
    # Authored cinematic marks in Augustus and Theresa's homes stay fixed.
    lots=[
        ('untitled1_2','Augustus','Saffron','Workshop',14950,-6080,'Fire8_2'),
        ('untitled2','Children','Ivory','Family',18055,-7703,'Fire2_2'),
        ('untitled3_148','South lane','Rose','Hearth',16400,-4270,'Fire6'),
        ('untitled5','Shared hearth','Juniper','Hearth',18250,-5990,'Fire4'),
        ('untitled6','Theresa','Rose','Flowers',21689,-8210,'Fire14'),
        ('untitled7_130','East lane','Saffron','Mender',23050,-6620,'Fire7_6'),
        ('untitled9_186','Hunter','Juniper','Tracker',21200,-6400,'Fire9_10'),
        ('untitled10_212','Weavers','Ivory','Mender',16900,-5520,'Fire10_12'),
        ('untitled11','South pasture','Rose','Family',23456,-4143,'Fire11'),
        ('untitled12','Farm','Ivory','Family',22568,-9320,'Fire13'),
        ('untitled13','Copper lane','Saffron','Tracker',22400,-5220,'Fire21'),
        ('untitled14_169','Quarry','Juniper','Workshop',26596,-10893,'Fire12_2')]
    fixed={k:at(a) for k,a in aa.items()}
    moved=set()
    for key,title,colour,kit,x,y,fire in lots:
        a=aa[key]
        x0,y0,_=fixed[key]
        folder='Tents/'+title
        floor=next(o for o in aa.values() if nm(o).startswith('FLOOR') and abs(at(o)[0]-x0)<2 and abs(at(o)[1]-y0)<2)
        for k,b in aa.items():
            if b in [a,floor] or k in moved or b.get_attach_parent_actor() or 'GEN_VARIABLE' in k:continue
            xx,yy,zz=fixed[k]
            if not (-500<zz<20 and abs(xx-x0)<408 and -706<yy-y0<112):continue
            if b.get_class().get_name() in ['LevelSequenceActor','CineCameraActor','FriendlyMovingNPC_C','PatrolPath_C','BP_PlayerSpawnLocation_C','BP_EnemySpawnLocation_C','BlockingVolume','GroupActor','BP_BattleController_C']:continue
            if (x,y)!=(x0,y0):
                move(b,xx+x-x0,yy+y-y0,zz);moved.add(k)
        prop('Canvas'+colour,x,y,-343,folder,title+' | canvas',a,collision=False,tags=['RB_Shell'])
        prop('Lining',x,y,-343,folder,title+' | packed earth',floor,tags=['RB_Detail'])
        prop(kit,x,y,-343,folder,title+' | '+kit,collision=False,tags=['RB_Detail'])
        fx,fy=x-108,y-302
        # All original fire effects remain live above the cooking stones.
        move(aa[fire],fx,fy,-332)
        prop('Cookpot',fx,fy,-336,folder,title+' | embers',collision=False,tags=['RB_Detail'])
    log('households',len(lots),'repositioned',len(moved))
    prop('Commons',19600,-7200,-341,'Hearth','The common fire',aa['RCSM_Campfire_Rocks_LitSM_Campfire_Rocks_Lit'])
    prop('Priory',20006,-9050,-343,'Priory','High Priest house')
    prop('Privy',21238,-9485,-343,'Priory','Outhouse',aa['uploads_files_1013334_OUT+HOUSE_2'])
    prop('Reception',19678,-9464,29668,'Priory','Secretary and waiting room',collision=False,tags=['RB_Ground'])
    prop('Quarters',19678,-9464,29797,'Priory','Private quarters',collision=False,tags=['RB_Loft'])
    prop('Well',24207,-6251,-343,'Water','Public well',aa['SM_Well_2'])
    move(aa['GirlByTheWell_2'],24102,-6216,-307)
    prop('GardenWell',20205,-8580,-340,'Priory','Garden well',aa['SM_Well2'])
    prop('Pipe',24207,-6251,-343,'Water','From well to cistern',collision=False)
    move(aa['OldManLoot_2'],24733,-5580,-305)
    for i,(name,x,y,key) in enumerate([('Cistern',24828,-4460,'Building1_2'),('Widow',25700,-4840,'building2_14'),('Drones',21734,-4350,'Building4'),('Masons',19000,-4260,None)]):
        prop(name+'Room',x,y,-343,'Ruins/'+name,name+' | open room',tags=['RB_Detail'])
        prop(name+'Front',x,y,-343,'Ruins/'+name,name+' | facade',aa.get(key),collision=False,tags=['RB_Shell','RB_'+name])
    # Keep the tower travel door and the return spawn on the new terrace.
    prop('RoseTower',23850,-10450,57,'Rose Tower','Bell tower and crane',aa['TOWER_untitlefffcombid2_2__1_17'],scale=(1,1,1.055))
    for k in ['skinneydooreastwest_2','PlayerStart2_3','RediitDog_2','RediitWoman_2']:
        a=aa[k];x,y,z=at(a);move(a,x,y,z+400)
    for k,x,y in [('BP_Chest11',23732,-10630),('BP_Chest2_2',23731,-11061),('BP_ChestLocked2_2',23600,-10492),('RediitWoman3_2',24140,-11080)]:
        move(aa[k],x,y,1973)
    prop('Mine',25170,-10107,-343,'Quarry','Mine and haul rails',rot=90)
    # Soft curves hand-plotted on the 1m grid. No ground collision on the landscape overlays.
    roads={}; verge=set()
    def route(*waypoints,r=132):
        for (x0,y0),(x1,y1) in zip(waypoints,waypoints[1:]):
            n=int(math.hypot(x1-x0,y1-y0)/28)+1
            for t in range(n+1):
                x=x0+(x1-x0)*t/n;y=y0+(y1-y0)*t/n
                for i in range(math.floor(x/100)-2,math.floor(x/100)+3):
                 for j in range(math.floor(y/100)-2,math.floor(y/100)+3):
                  dist=math.hypot(i*100+50-x,j*100+50-y)
                  if dist<r:
                   roads[i,j,0]=rng.choice(['Worn','Ochre','Dust','Dust'])
                  elif dist<r+91:verge.add((i,j,0))
    route((14400,-4740),(15500,-4750),(16100,-5100),(16250,-6310),(17300,-7050),(18700,-7230),(19600,-7200),(20400,-7430),(21800,-7350),(22950,-7660),(23900,-7290),(24200,-6380),r=166)
    route((16250,-6310),(15900,-7530),(16000,-8300),(17400,-8410),(17600,-7560),(17300,-7050))
    route((16000,-8230),(15400,-8230),(15360,-8500))
    route((19600,-7170),(19980,-7950),(20010,-8700),(20006,-9060),r=159)
    route((19600,-7200),(19800,-6260),(19550,-5490),(19700,-4750),(19200,-3930))
    route((15500,-4750),(16100,-3910),(17300,-3920),(17600,-4860),(18550,-5400),(19550,-5490),(21000,-5160),(22250,-4820),(23200,-5050),(24250,-4630),(25470,-4480))
    route((20950,-7350),(20500,-6480),(21000,-6000),(21000,-5160))
    route((21950,-7300),(22100,-8240),(21950,-9240),(21320,-9220),(21030,-8150),(20100,-7910))
    route((23850,-7400),(23940,-8270),(23850,-9140),r=171)
    route((23850,-8300),(24850,-8700),(25300,-9980),(26200,-10040),(26600,-10890))
    route((23700,-7200),(23500,-6080),(24050,-5620),(24400,-4790),(24750,-4170),(25700,-4520))
    for (_,_,_,_,x,y,_),target in zip(lots,[(15500,-5100),(17500,-7110),(16100,-3900),(18500,-5390),(21600,-7350),(23500,-6040),(21000,-5990),(16100,-5100),(23200,-3770),(22000,-8900),(22200,-4830),(26600,-10100)]):
        route((x,y),(x,y+148),target,r=104)
    route((17300,-3950),(18900,-3870),(19700,-4030),(20700,-4210),(21700,-4050),(23150,-3820),(24350,-4000),(24820,-4440))
    route((21734,-4350),(21700,-4050))
    for i in range(190,202):
        for j in range(-78,-66):
            if math.hypot(i-195.5,j+72.5)<4.9:roads[i,j,0]='Plaza' if math.hypot(i-195.5,j+72.5)<4.1 else 'Ochre'
    for i in range(195,209):
        for j in range(-90,-82):
            if math.hypot((i-201.5)*.69,j+86.5)<5.1:roads[i,j,0]='Moss' if i not in (199,200) else 'Plaza'
    for i,j,k in list(roads):
        if any(abs(i*100+50-x)<375 and -660<j*100+50-y<-21 for _,_,_,_,x,y,_ in lots):roads.pop((i,j,k))
    for i,j,k in sorted(verge-set(roads)):
        if rng.random()<.135:
            x,y=i*100+50,j*100+50
            if any(abs(x-tx)<460 and -706<y-ty<90 for _,_,_,_,tx,ty,_ in lots) or y<-9050 or x>24400:continue
            prop('Brush'+str(rng.randrange(2)),x,y,-343,'Ground cover',collision=False,rot=rng.randrange(180))
    # Stair blocks span two cells for every course, with an intermediate flat landing.
    raised={}
    for j in range(22):
        depth=[1,1,2,2,2,2,2,3,3,4,4][j] if j<11 else 4
        for i in range(-7,8):
            if j<2 and abs(i)>5 or j>19 and abs(i)>6:continue
            stairs=abs(i)<=1 and j in [0,1,2,3,7,8,9,10]
            for h in range(depth):
                raised[i,-j,h]=('Rise'+str((j if j<4 else j-7)%2)) if stairs and h==depth-1 else ('Ashlar' if abs(i)<5 or h==depth-1 else 'OchreRock')
    quarry={}
    for i in range(11):
        for j in range(9):
            if i<6 and 2<=j<7:continue
            high=min(4,1+int((abs(j-4)+i)/4))
            for h in range(high):quarry[i,j,h]='OchreRock'
    # Dress the new routes. Keep freestanding windows off the old compound footprint.
    for k,a in aa.items():
        if k.startswith(('SM_HouseAddon_Window_','SM_Fence_Pole')) or k in ['Chimney7_10','Chimney8','Walls_IslaTwo_5','LampPost13','lamp23_2','SM_Woof_Fence_147','SM_Woof_Fence_73','RCLantern_64','RCLantern_66','SpotLight6_2','SpotLight7','RectLight_1','RectLight2_4','PointLight10_2']:
            retire(a)
    # A lower density still catches the sun behind the buildings, leaving the actors readable.
    fog=aa['ExponentialHeightFog_1'].get_component_by_class(u.ExponentialHeightFogComponent)
    if fog:
        fog.modify()
        log('fog',fog.get_editor_property('fog_density'))
        setp(fog,fog_density=.0065,start_distance=980.,fog_max_opacity=.52)
    pp=aa['PostProcessVolume_0']
    pp.modify()
    settings=pp.get_editor_property('settings')
    for key,val in [('bloom_intensity',.23),('lens_flare_intensity',.0),('vignette_intensity',.32),('depth_of_field_fstop',7.)]:
        try:
            settings.set_editor_property('override_'+key,True)
            settings.set_editor_property(key,val)
        except Exception as ex:log('setting skipped',str(ex))
    setp(pp,settings=settings)
    for x in [20551,20722,20893]:prop('GardenWall',x,-9138,-343,'Priory',collision=False)
    for x,y in [(19668,-8360),(19827,-8380),(20505,-8375),(20698,-8360),(19701,-8890),(20297,-8956),(20623,-8915),(20399,-8908),(19710,-8500),(20724,-8590)]:
        prop('Marigolds',x,y,-341,'Priory/Flowers',collision=False)
    prop('WidowKeepsakes',25700,-4840,-343,'Ruins/Widow',collision=False,tags=['RB_Detail'])
    prop('Bunting',20005,-8243,-342,'Priory',collision=False)
    prop('Bunting',19600,-7710,-343,'Hearth',collision=False)
    prop('Grocer',17728,-8435,-343,'Market')
    prop('Grocer',17395,-8478,-343,'Market')
    for side in [-1,1]:
        for j in range(2):prop('WatchFire',23850+side*(310+85*j),-9180-j*700,-143+j*200,'Rose Tower',collision=False)
    for y,z in [(-9120,-343),(-9820,-143)]:prop('StairCheeks',23850,y,z,'Rose Tower',collision=False)
    for i,j,h in sorted(verge-set(roads)):
        if any(abs(i*100+50-x)<370 and -650<j*100+50-y<0 for _,_,_,_,x,y,_ in lots):continue
        roads[i,j,h]='Fringe'
    for a in aa.values():
        if a.actor_has_tag('RB_Shell'):log('shell',nm(a),a.get_actor_label())
    layers(world,[('Pilgrim routes and garden',14000,-11400,-441,False,{(i-140,j+114,h):v for (i,j,h),v in roads.items()}),('Tower | two terraces',23800,-9220,-343,True,raised),('Quarry | cut stone banks',24600,-10580,-343,True,quarry)])
    log('built',len(roads),len(raised),len(quarry))
def refine(world):
    assert world.get_path_name().startswith(root+'/NewRediitCampV2.')
    aa={nm(a):a for a in E.get_all_level_actors()}
    def move(key,x,y,z,yaw=None):
        a=aa[key]
        a.modify()
        a.set_actor_location_and_rotation(V(x,y,z),R(0,0,yaw) if yaw is not None else a.get_actor_rotation(),False,True)
    def extra(name,x,y,z,folder,tag):
        a=spawn(world,u.StaticMeshActor,x,y,z,name,folder)
        setp(a.static_mesh_component,static_mesh=mesh(name))
        a.static_mesh_component.set_collision_profile_name('NoCollision')
        setp(a,tags=[tag])
    # Open the door between the left and right drone stations. Preserve all seven drones.
    move('SM_Table7',21490,-4530,-334,90)
    move('sleepingbagsMap23',21587,-4405,-335)
    move('sleepingbagsMap24',21887,-4405,-335)
    move('Fire15',21642,-4602,-337)
    move('Generator_2',21486,-4874,-300)
    move('Generator2',14629,-6333,-300)
    move('SM_Table_13',14695,-6505,-338)
    move('lamp13',14695,-6505,-287)
    move('RBMineandhaulrails',25090,-9856,-343,0)
    move('RCByre',22978,-9040,-343)
    move('RCLantern_64',23670,-9680,-143)
    move('RCLantern_66',24330,-9680,-143)
    # The two decorative lamps were removed in the previous pass. Stair fires provide the light.
    anchor=aa['RCSM_Campfire_Rocks_LitSM_Campfire_Rocks_Lit']
    anchor.modify()
    setp(anchor,tags=['RB_Hearth'])
    extra('Register',20343,-9173,29669,'Priory','RB_Ground')
    for k,a in aa.items():
        if a.actor_has_tag('RC_Canvas'):
            x,y,z=a.get_actor_location().to_tuple()
            extra('TentPoles',x,y,z,str(a.get_folder_path()).split('/',1)[1],'RB_Detail')
        if k.startswith('RBBrush') and any(abs(a.get_actor_location().x-x)<320 and abs(a.get_actor_location().y-y)<d for x,y,d in [(21734,-4640,300),(24828,-5050,607),(25700,-5250,440),(19000,-4510,300)]):
            a.set_actor_hidden_in_game(True)
            setp(a.static_mesh_component,static_mesh=None)
    # Keep the dormant material in the cook graph even if no other map uses this effect.
    pp=aa['PostProcessVolume_0']
    settings=pp.get_editor_property('settings')
    w=settings.get_editor_property('weighted_blendables')
    blends=list(w.get_editor_property('array'))
    blends.append(setp(u.WeightedBlendable(),weight=0.,object=L.load_asset(root+'/Art/M_RB_Surround')))
    setp(w,array=blends)
    setp(settings,weighted_blendables=w)
    pp.modify()
    setp(pp,settings=settings)
    log('refined')

