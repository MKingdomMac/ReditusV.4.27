"""Deep Heremus | Rose Viaduct. Build only in an isolated copy of DeepHeremus."""
from pathlib import Path
import runpy
import unreal as u

E,L,V=u.EditorLevelLibrary,u.EditorAssetLibrary,u.Vector
here=Path(__file__).resolve().parent
root='/Game/Art/DeepHeremus/'
dest=root+'BattleCourt'
folder='Deep Heremus/Rose Viaduct'
scene_path='/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleSceneActor'
sites=('EnemyNPC1_2','EnemyNPC13','EnemyNPC20','EnemyNPC29','EnemyNPC36')
origin=V(52800,-11800,1370)
pieces=('CourtPaving','CourtPortico','CourtViaduct')
def asset(name):
    obj=L.load_asset(name)
    assert obj,name
    return obj

def import_parts():
    api=runpy.run_path(str(here.parent/'Highway/Haulage/ImportHaulage.py'))
    take=api['take']
    take.__globals__.update(src=here,dest=dest)
    mat=asset(root+'StatueTown/M_DH_StatueSquare')
    for part in pieces:
        name='SM_DH_'+part
        new=not L.does_asset_exist(dest+'/'+name)
        ob=take(name,'.fbx')
        if new:
            ob.set_material(0,mat)
            api['save'](ob)
        assert ob.get_material(0)==mat
        u.log('COURT mesh '+str((name,ob.get_bounds().origin.to_tuple(),ob.get_bounds().box_extent.to_tuple())))

def place(kind,label,section,x,y,z,yaw=0,pitch=0,roll=0):
    p=origin+V(x,y,z)
    rot=u.Rotator(roll,pitch,yaw)
    obj=(u.SilkBuilder.place(E.get_editor_world(),kind,p,rot) if hasattr(u,'SilkBuilder')
         else E.spawn_actor_from_class(kind,p,rot))
    assert obj and obj.get_outer().get_path_name()=='/Game/maps/DeepHeremus.DeepHeremus:PersistentLevel'
    obj.set_actor_location(p,False,True)
    obj.set_actor_rotation(rot,False)
    obj.set_actor_label('DH | '+label)
    obj.set_folder_path(folder+('/'+section if section else ''))
    obj.set_editor_property('tags',list(obj.get_editor_property('tags'))+['DHRoseCourt'])
    return obj

def prop(group,name,label,x,y,z,yaw=0,size=1,pitch=0,roll=0):
    if name.startswith('Rock'):
        path='/Game/StaticMeshes/DeepHeremus_SM/Desert_Rocks_Pack_Cube_'+name[-3:]
    else:
        area={'MagiciaTower':'MagiciaTower','FallenTower':'Highway','SundownCoach':'Highway',
              'Wayfarer':'Highway','CopperBowser':'Highway','FabriciusBillboard':'FabriciusBillboard'}.get(name,'StatueTown')
        if name.startswith('Kit_'):area='StatueTown/Modules'
        path=(dest+'/' if name in pieces else root+area+'/')+'SM_DH_'+name
    obj=place(u.StaticMeshActor,label,group,x,y,z,yaw,pitch,roll)
    c=obj.static_mesh_component
    c.set_static_mesh(asset(path))
    c.set_collision_profile_name('NoCollision')
    c.set_editor_property('generate_overlap_events',False)
    c.set_cast_shadow(group=='Terrace' and name not in ('CourtPaving','CourtPortico'))
    obj.set_actor_scale3d(V(*size) if isinstance(size,tuple) else V(size,size,size))
    return obj

def lamp(label,x,y,z,color,power,radius):
    obj=place(u.PointLight,'Court '+label,'Light',x,y,z)
    c=obj.get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_cast_shadows(False)
    c.set_light_color(u.LinearColor(*color))
    c.set_intensity(power)
    c.set_attenuation_radius(radius)

def scenery():
    prop('Terrace','CourtPaving','Rose compass',0,0,-8)
    prop('Terrace','CourtPortico','Tram gates',0,0,-8)
    # The platform stays empty in the middle, including the camera and run-up lanes.
    prop('Terrace','ArcLamp','West lamp',-541,-420,-7,-25,1.29)
    prop('Terrace','ArcLamp','East lamp',615,-410,-7,28,1.23)
    prop('Terrace','SalvageLorry','Derelict lorry',-920,10,-9,13,.94)
    prop('Terrace','Wayfarer','Sunken cab',947,24,-18,156,1.12)
    prop('Terrace','RoseStandard','Ticket flag',-1190,422,-8,36,1.4)
    prop('Terrace','RoseStandard','Platform flag',1190,414,-8,157,1.5)
    prop('Terrace','Kit_Dress_Barrels','Spilled barrels',-919,-497,-8,0,.94)
    # Steel rail spans recede in opposite directions. The gap opens onto the horizon.
    prop('Bridge','CourtViaduct','North bridge',-456,-1870,182,174,1.2,-4)
    prop('Bridge','CourtViaduct','South bridge',797,-1962,348,2,1.16,4)
    prop('Bridge','SundownCoach','Last tram',-1320,-1779,144,174,1.09,-4)
    prop('Bridge','WaterTank','East water tower',1510,-1450,-397,0,1.64)
    prop('Bridge','ClockHouse','Old station clock',-1060,-2310,-431,0,1.69)
    prop('Bridge','CanalHouse','Station wing',-2274,-1813,-232,0,1.42)
    prop('Bridge','FallenTower','Fractured facade',2183,-3143,-440,70,.81)
    prop('Bridge','Rock014','Brass bluff',-1483,-976,-791,50,1.52)
    prop('Bridge','Rock015','Coach bluff',2035,-1212,-1255,90,1.4)
    prop('Bridge','Rock009','Foundry foundation',-2524,-1896,-1374,0,1.86)
    prop('Bridge','Rock013','Eastern escarpment',3374,-2672,-1680,0,1.56)
    prop('Bridge','Rock013','Crossing',-120,-1900,-2029,90,1.46)
    prop('Skyline','MagiciaTower','Magicia ruin',-1650,-5712,-1621,0,.994)
    prop('Skyline','MagiciaTower','Broken spire',3314,-7216,-2413,90,1.08,-7)
    prop('Skyline','MagiciaTower','Old offices',-4207,-6592,-2081,180,.82,6)
    prop('Skyline','Rock009','West ridge',-5595,-5617,-1220,24,2.88)
    prop('Skyline','Rock013','Red mesa',-2236,-5582,-2457,63,2.9)
    prop('Skyline','Rock013','Rose mesa',2977,-5332,-2471,75,3.15)
    prop('Skyline','Rock015','South ridge',6138,-6466,-1436,20,3.8)
    prop('Skyline','Rock013','Saddle',126,-7812,-1744,5,(5.2,2.75,2.47))
    prop('Skyline','Rock015','Far chimney',1646,-6812,-1082,70,(1.65,2.61,3.03))
    prop('Skyline','Rock014','Wind shelf',-3530,-7802,-527,39,(4.6,2.9,5.5))
    prop('Skyline','Rock009','Shale bed',-510,-4539,-1430,46,(2.2,1.56,1.805))
    # Reverse angle for the moving battle camera.
    prop('Reverse','RoseArcade','Concourse',0,1740,-68,180,2.25)
    prop('Reverse','MotorWorks','Engine sheds',1232,2097,-193,180,2.13)
    prop('Reverse','WaterTank','Water stop',-1030,1823,-262,180,1.3)
    for side,title in [(-1,'West'),(1,'East')]:
        prop('Reverse','Rock013',title+' cutting',side*3140,1555,-1321,50,1.9)
        prop('Reverse','Rock015',title+' outcrop',side*2263,401,-711,34,1.65)
        lamp(title+' lantern',side*565,-358,212,(1,.42,.095),11800,438)
        lamp(title+' fill',side*418,344,275,(.45,.75,1),7900,630)
    # Local colour grading is confined to the camera space of this set.
    vol=place(u.PostProcessVolume,'Viaduct light','Light',0,0,254)
    _,extent=vol.get_actor_bounds(False)
    vol.set_actor_scale3d(V(*(2600/r for r in extent.to_tuple())))
    vol.set_editor_property('unbound',False)
    vol.set_editor_property('priority',825.)
    settings=vol.get_editor_property('settings')
    for key,value in dict(white_temp=6510.,white_tint=0.,color_grading_intensity=0.,
         bloom_intensity=.12,lens_flare_intensity=0.,auto_exposure_bias=-.74,
         color_saturation=u.Vector4(1,1,1,.96),color_gain=u.Vector4(1.,.99,1.033,.94),
         color_gamma=u.Vector4(.99,1.,1.036,1.01),scene_color_tint=u.LinearColor(.89,.905,.948,1)).items():
        settings.set_editor_property('override_'+key,True)
        settings.set_editor_property(key,value)
    vol.set_editor_property('settings',settings)

def build():
    assert 'SilkTest' in u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
    assert E.get_editor_world().get_name()=='DeepHeremus'
    actors={a.get_name():a for a in E.get_all_level_actors()}
    assert not any(a.actor_has_tag('DHRoseCourt') for a in actors.values())
    host=actors['BP_InteractionBattle2']
    for key in sites:assert actors[key].get_editor_property('battle')==host,key
    import_parts()
    scene=place(L.load_blueprint_class(scene_path),'Rose Viaduct Battle Scene','',0,0,0)
    assert scene.get_editor_property('staticCamera')
    for side in ['playerSpawnLocations','enemySpawnLocations']:
        markers=scene.get_editor_property(side)
        assert len(markers)==4 and all(markers)
    for key in sites:
        actors[key].modify()
        actors[key].set_editor_property('battle',scene)
    scenery()
    runpy.run_path(str(here/'VerifyCourt.py'))['check']()
    assert E.save_current_level()
    u.log('COURT saved '+scene.get_name())
