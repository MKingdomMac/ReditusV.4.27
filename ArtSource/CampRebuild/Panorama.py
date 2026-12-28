"""Panorama blockout. Applied to the staged camp after the room and shot passes."""
from pathlib import Path
import runpy,math,random,json
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Layers.py')).items() if not k.startswith('_')})
def restage(world,bindings):
    assert world.get_path_name().startswith(root+'/NewRediitCampV2.')
    rng=random.Random(111)
    aa={nm(a):a for a in E.get_all_level_actors()}
    assert 'RBPilgrimroutesandgarden' in aa
    loc={k:a.get_actor_location().to_tuple() for k,a in aa.items()}
    def mov(k,x,y,z=None,yaw=None):
        a=aa[k];a.modify()
        a.set_actor_location_and_rotation(V(x,y,z if z!=None else loc[k][2]),R(0,0,yaw) if yaw!=None else a.get_actor_rotation(),False,True)
    def shift(k,dx,dy,dz=0):
        x,y,z=loc[k];mov(k,x+dx,y+dy,z+dz)
    def decommission(k):
        a=aa[k];a.modify();a.set_folder_path('Rebuild/Legacy references')
        a.set_actor_enable_collision(False);a.set_actor_hidden_in_game(True)
        if isinstance(a,u.StaticMeshActor):setp(a.static_mesh_component,static_mesh=None,override_materials=[])
        else:
            for c in a.get_components_by_class(u.PrimitiveComponent):c.set_visibility(False,True)
    def add(name,x,y,z=-343,group='Public square',scale=1,yaw=0,block=False):
        a=spawn(world,u.StaticMeshActor,x,y,z,name,group)
        a.set_actor_rotation(R(0,0,yaw),True);a.set_actor_scale3d(V(*scale) if isinstance(scale,tuple) else V(scale,scale,scale))
        setp(a.static_mesh_component,static_mesh=mesh(name))
        a.static_mesh_component.set_collision_profile_name('BlockAll' if block else 'NoCollision')
        return a
    # Translate footage and its keyed puppets around the same focal point.
    offsets={'Theresa':(-3639,-70),'CraftTutorial':(1120,2940),'CraftTutorial2':(1120,2940),
             'TheresaSayNO':(200,-3680),'TheresaDesertRose':(200,-3680),'SayYestoTheresa':(200,-3680),'DroneMalf':(-1934,680)}
    fixed=set()
    for p,items in bindings.items():
        if not p.startswith('/Game/CampV2/Cinematics/'):continue
        name=p.split('/')[-1]
        if name not in offsets:continue
        a=L.load_asset(root+'/Cinematics/'+name);a.modify()
        for b,(label,targets) in zip(a.get_bindings(),items):
            if not targets or 'BP_GoodSky_2' in targets:continue
            for k in targets:
                if k in aa:shift(k,*offsets[name]);fixed.add(k)
            for t in list(b.get_tracks()):
                if '3DTransform' not in nm(t.get_class()):continue
                for sec in t.get_sections():
                    for ch,d in zip(list(sec.get_channels())[:2],offsets[name]):
                        if ch.has_default():ch.set_default(ch.get_default()+d)
                        for key in list(ch.get_keys()):key.set_value(key.get_value()+d)
        assert L.save_loaded_asset(a,False)
    # NPCs and assignable quest objects stay in their original household groups.
    lots=[
     ('untitled1_2',14950,-6080,3),('untitled2',17130,-7420,0),
     ('untitled3_148',16400,-4990,2),('untitled5',16100,-7080,1),
     ('untitled6',18050,-8280,0),('untitled7_130',22840,-7340,2),
     ('untitled9_186',21690,-7830,1),('untitled10_212',17510,-4880,0),
     ('untitled11',18620,-4900,3),('untitled12',22290,-8730,2),
     ('untitled13',15300,-7100,3),('untitled14_169',16490,-7910,1)]
    # Three western lanes form a crescent. Supply the doors from the courtyard rather than a grid.
    zones=[]
    for key,x,y,i in lots:
        x0,y0,_=loc[key]
        zones.append((x0,y0,x-x0,y-y0,423,707,140))
        add('DoorCloth'+str(i),x,y,group='Doorsteps')
    zones.extend([(21734,-4350,-1934,680,338,631,110),(24828,-4460,-2968,940,381,1240,130),
                  (25700,-4840,-1880,1170,346,892,113),(19000,-4260,-1180,550,375,581,80)])
    for k in ['RBPilgrimroutesandgarden','TileMap_Terrain_2','RBQuarrycutstonebanks']:
        assert E.destroy_actor(aa.pop(k))
    for k,a in aa.items():
        x,y,z=loc[k];cl=nm(a.get_class())
        if k in fixed or a.get_attach_parent_actor() or 'GEN_VARIABLE' in k or z>2750:continue
        if not (13300<x<27300 and -12400<y<-2920):continue
        sm=nm(a.static_mesh_component.static_mesh) if isinstance(a,u.StaticMeshActor) and a.static_mesh_component.static_mesh else ''
        if (sm in ['Walls_IslaTwoCornerTurret','Walls_Wall','SM_SandStormPlane','SM_TileMapTerrain','SM_Woof_Fence_7','SM_RC_Rail','SM_RC_Lantern','SM_RC_Arch','SM_Cemetary_Gates_01e','SM_Cemetary_Gates_01b','SM_GodrayCone_02','GodrayCone_01','SM_RB_Bunting','SM_RB_GardenWall','SM_RB_Grocer','SM_RC_Byre','SM_Ruins_3_B','SM_Ruins_3_D','SM_Ruins_2','Track6','Track1','SM_Shed','MarketCoverSmall_mdl','SM_RC_Trough'] or
            k.startswith(('RBBrush','SM_HouseAddon_Window','SM_Fence_Pole','Pipe','RCLantern')) or
            ('Tree' in cl or 'TRee' in cl) and x<25800 or cl in ['LampPost_C','DecalActor'] or k.startswith('GreenTrees_Sprite') or
            sm.startswith('SM_RediitBazaar_') or (sm in ['Bricksnshitbitch','SM_Hay_Bale_Set2','SM_Hay_Bale','SM_Hay_Bale_Set1'] and x<25100)):
            decommission(k);continue
        if cl in ['LevelSequenceActor','CineCameraActor','BP_LaserSimpleWall_C','BlockingVolume','BP_InteractionDetector_C','GroupActor','FriendlyMovingNPC_C','PatrolPath_C','BP_FastTravel_C','Cow_C','PlayerStart','BP_ShopCharacter_C','BP_Forge_C','BP_InteractionBattle_C','BP_Camera_C','BP_PlayerSpawnLocation_C','BP_PlayerUnitForwardLocation_C','BP_EnemySpawnLocation_C','BP_TrainingDummy_C','BP_BattleController_C','TileMapTerrainActor','BP_Chest_C'] or k in ['RediitMan11_5','RediitMan6_2','PimpOutMyDroid_2','Herdsman_4','BoyChild2_8','TriggerVolume32_3','Mech1_2','Generator3','BigFather_2']:continue
        if k in ['BlackSmith_Forge_01_2','House_Side_Extension_01_5','Blacksmith_Tong_01_2']:
            shift(k,1120,2940);continue
        if sm=='SM_RC_Bench' or a.actor_has_tag('RB_Hearth') or k=='RCCookingfire':shift(k,-650,580);continue
        if k in ['SM_Well_2','GirlByTheWell_2']:shift(k,-3577,-289);continue
        if k=='RBFromwelltocistern':decommission(k);continue
        if k=='RBMineandhaulrails':mov(k,25000,-8070,-343,0);continue
        if k=='SM_Well2':mov(k,19882,-8290,-342);continue
        if k=='RediitWoman11_2':mov(k,20540,-8475,-299);continue
        if k in ['SM_Table_19','BoyChild_2','GirlChild_2']:shift(k,-574,201);continue
        if k.startswith('RBMarigolds'):continue
        if k in ['CultWomanSecretary_2','Door_2','TriggerVolume6_3']:continue
        for xx,yy,dx,dy,w,d,f in zones:
            if abs(x-xx)<w and -d<y-yy<f and -525<z<350:
                if dx or dy:shift(k,dx,dy)
                break
    # Both plot branches at the western gate and the corresponding return spawn.
    for k in ['skinnydoornorth2_2','TriggerVolume32_3','PlayerStart_1']:shift(k,200,-3680)
    add('Threshold',14650,-8425,group='Market',scale=1.45,yaw=-90,block=True)
    for j,k in enumerate(['ShopCharacter_2','ShopCharacter2_5','ShopCharacter3','ShopCharacter4']):
        x=15750+602*j;y=-9550+abs(j-1)*80
        add('Arcade'+str(j%3),x,y,group='Market',scale=1.32,block=True)
        mov(k,x,y-34,-299)
    mov('Mech1_2',15488,-8870,-391);mov('PimpOutMyDroid_2',15677,-8830,-296)
    mov('Generator3',15555,-8998,-300)
    mov('BigFather_2',17031,-7935,-297)
    mov('BP_FastTravel_2',15815,-8390);mov('PlayerStart4_6',15815,-8390)
    mov('BP_FastTravel2',22300,-6650);mov('PlayerStart7_3',22300,-6650)
    # Shift the training circle together, leaving the street in front of Augustus open.
    for k in ['BP_TrainingDummy_2','BP_InteractionBattle_2','BP_Camera_2','BP_PlayerSpawnLocation_2','BP_PlayerUnitForwardLocation_2','BP_EnemySpawnLocation_2']:
        shift(k,850,1210)
    # Realigned patrol origins keep moving villagers out of the new ruined rooms.
    for k in ['PatrolPath3_9','PatrolPath4_13','PatrolPath_7','FriendlyMovingNPC_2','FriendlyMovingNPC3','FriendlyMovingNPC4']:shift(k,-585,-1020)
    for k in ['PatrolPath5_22','FriendlyMovingNPC5','FriendlyMovingNPC7_5']:shift(k,85,-292)
    for k in ['FriendlyMovingNPC9_11','FriendlyMovingNPC8_8']:shift(k,-210,120)
    mov('BP_MainQuestNPC_2',19630,-5780,-305)
    for k in ['SequenceCharacter2_2','SequenceCharacter3_5']:shift(k,-1300,-770)
    mov('RediitMan11_5',18198,-6540);mov('RediitMan6_2',18840,-7160)
    mov('BP_Chest12_2',24597,-5920);mov('BP_Chest7_2',18499,-7830)
    mov('BP_Chest5_14',20309,-4000);mov('BP_Chest10_2',17338,-3860)
    mov('BP_Chest6',15830,-4970);mov('BP_Chest_2',16750,-4745)
    add('Aqueduct',20630,-6540,group='Water')
    add('Parish',20006,-8490,group='Priory/Garden',block=True)
    for x,y in [(19345,-8560),(20670,-8685)]:add('Olive',x,y,-340,'Priory/Garden',1.12,block=True)
    add('Bunting',20008,-7840,group='Priory/Garden',scale=.85)
    add('Paddock',24400,-6200,group='Byre',block=True)
    mov('Herdsman_4',23606,-5980,-307);mov('BP_Forge_2',23079,-6489,-304)
    mov('BoyChild2_8',23934,-5987,-296)
    for i,k in enumerate(['Cow_2','Cow2','Cow3','Cow4','Cow5','Cow6','Cow7','Cow8']):
        mov(k,23984+(i%4)*263,-6412+365*(i//4)+rng.randrange(-70,65),-298)
    for i,k in enumerate(['MineCart5','MineCart','MineCart2','MineCart3','MineCart4']):
        if k in aa and loc[k][0]<26000:mov(k,24816+175*i,-7795,-332)
    # Clear old wheel-spoke roads. The one-metre cells carry an open courtyard, crescent lanes and orchard.
    earth={};ridge={}
    for i in range(121):
        for j in range(77):
            x=14150+i*100;y=-10850+j*100
            if ((x-20100)/6370)**2+((y+7070)/4820)**2>1.36:continue
            title='Earth'
            r=math.hypot((x-19000)*.78,y+6620)
            garden=math.hypot((x-20006)*.607,y+8490)
            arc=math.hypot((x-19100)*.68,(y+6550)*1.05)
            if r<870+50*math.sin(x*.012) or abs(arc-1840)<181 or abs(y+6490+215*math.sin(x*.0016))<160 or abs(x-19950)<163 and -9150<y<-6700 or -8890<y<-8240 and x<18200 or abs(y+4830)<100 and x>19000:title='Path'
            if garden<638:title='Green' if abs(x-20006)>110 else 'Path'
            if 23500<x<25300 and -6780<y<-5670:title='Path'
            if -11200<y<-9200 and 23100<x<24600:continue
            earth[i,j,0]=title
    # Broken mesa skyline behind the encampment and two descending headlands around the old rail cutting.
    for i in range(67):
        y=round(1.2*math.sin(i*.22)+.64*math.sin(i*.93))
        if 47<i<56:continue
        for j in range(3):
            h=2+int(1.7*math.sin(i*.48)+1.5+(.6 if j==0 else 0))
            for z in range(h):ridge[i,y+j,z]='Mesa'+str(rng.randrange(2))
    for i in range(49,62):
        for j in range(4,18):
            if (i<55 and j<12) or (i<54 and j>13) or (i>59 and j>14):continue
            for z in range(rng.randrange(1,4)):ridge[i,j,z]='Mesa'+str(rng.randrange(2))
    for j in range(8,37):
        for i in [-1,0,63,64]:
            if i<2 and j<20 or i>61 and j>24:continue
            for z in range(1+rng.randrange(2)):ridge[i,j,z]='Mesa'+str(rng.randrange(2))
    layers(world,[('Basin | painted desert',14100,-10900,-442,False,earth),('Rim | red sandstone',13700,-11550,-361,False,ridge)])
    rim=next(a for a in E.get_all_level_actors() if a.get_actor_label()=='RB | Rim | red sandstone')
    rim.set_actor_scale3d(V(2,1.77,1.55))
    # Borders, flowers and shale are grouped, leaving the conversational clearings open.
    for i in range(74):
        x=rng.uniform(14800,25300);y=rng.uniform(-9900,-3740)
        if any(abs(x-tx)<509 and -804<y-ty<162 for _,tx,ty,_ in lots) or math.hypot(x-19000,y+6700)<745 or (18900<x<21100 and y<-7750) or (x>23100 and y<-5700):continue
        for j in range(rng.randrange(2,5)):
            add('Brush'+str(j%2),x+rng.randrange(-92,99),y+rng.randrange(-54,54),-340,'Ground cover',rng.uniform(.92,1.7),rng.randrange(170))
    for x,y in [(16700,-3730),(16780,-3640),(18460,-3690),(19315,-3910),(20478,-3720),(21050,-3880),(22790,-3760),(23080,-3830),(24590,-3640),(18840,-8650),(21240,-7540),(22800,-9200),(24610,-8130),(25410,-7980),(14710,-5010)]:
        add('Outcrop'+str(rng.randrange(2)),x,y,-339,'Escarpment',rng.uniform(1.18,2.2),rng.randrange(174))
    for k in ['BlockingVolume5_3','BlockingVolume10_12']:
        decommission(k)
    mov('BP_LaserSimpleWall_2',16900,-10100,-318)
    mov('BP_LaserSimpleWall2_5',21002,-10100,-318)
    log('panorama',len(earth),len(ridge))

