"""Reditus camp. Place the two existing encounters in one isolated training yard."""
from pathlib import Path
import runpy, unreal as u
here=Path(__file__).resolve().parent
home=runpy.run_path(str(here/'HomeStage.py'))
kit=home['kit']
L,E,V,R,load,edit,log,place,tags,art=[home[k] for k in ('L','E','V','R','load','edit','log','place','tags','art')]
M=u.MaterialEditingLibrary
X,Y=36000,22000
def ground():
    name='M_RC2_Practice'
    tools=kit['tools']
    enum=kit['enum']
    material=load(art+name) if L.does_asset_exist(art+name) else tools.create_asset(name,art[:-1],u.Material,u.MaterialFactoryNew())
    M.delete_all_material_expressions(material)
    edit(material,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT)
    for bump in (False,True):
        key='T_RC2_Practice'+('_N' if bump else '')
        job=edit(u.AssetImportTask(),automated=True,filename=str(here/(key+'.png')),destination_path=art[:-1],destination_name=key,replace_existing=True,save=False)
        tools.import_asset_tasks([job])
        assert job.imported_object_paths
        tile=edit(load(art+key),filter=u.TextureFilter.TF_NEAREST,srgb=not bump,
            compression_settings=enum(u.TextureCompressionSettings,'TC_Normalmap' if bump else 'TC_Default'),
            mip_gen_settings=enum(u.TextureMipGenSettings,'TMGS_SimpleAverage'))
        kit['save'](tile)
        sample=M.create_material_expression(material,u.MaterialExpressionTextureSample,-550,280 if bump else -120)
        edit(sample,texture=tile,sampler_type=enum(u.MaterialSamplerType,'SAMPLERTYPE_Normal' if bump else 'SAMPLERTYPE_Color'))
        assert M.connect_material_property(sample,'RGB',u.MaterialProperty.MP_NORMAL if bump else u.MaterialProperty.MP_BASE_COLOR)
    rough=M.create_material_expression(material,u.MaterialExpressionConstant,-260,170)
    edit(rough,r=.94)
    assert M.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
    M.recompile_material(material)
    kit['save'](material)
    return material
def validate():
    aa={a.get_name():a for a in E.get_all_level_actors()}
    director,=[a for a in aa.values() if isinstance(a,u.ReditusHouseChallenge)]
    arena=director.get_editor_property('arena')
    host=aa['EnemyNPC2_2']
    assert arena==host.get_editor_property('battle') and arena.actor_has_tag('RC_HisHissness')
    assert 'BP_BattleDummy' in str(list(u.SpiderLab.fields(host,True)))
    assert director.get_editor_property('rake')==load(art+'F_RC2_HissRake')
    check=[arena,arena.get_editor_property('staticCamera'),arena.get_editor_property('PlayerForwardLocation')]
    for side in ('playerSpawnLocations','enemySpawnLocations'):
        slots=list(arena.get_editor_property(side))
        assert len(slots)==4
        check+=slots
    for a in check:
        v=a.get_actor_location()
        assert abs(v.x-X)<1100 and abs(v.y-Y)<1550,(a.get_name(),v)
    elements=[a for a in aa.values() if a.actor_has_tag('RC_Practice')]
    assert len(elements)>=20
    log('Yard ready',len(elements),'parts, one shared scene and',len(check)-1,'child positions verified',check[1].get_actor_location())
def yard_piece(world):
    def piece(key,x,y,yaw=0,size=1,z=-3):
        a=home['grid']['spawn'](world,u.StaticMeshActor,X+x,Y+y,z,'Yard | '+key,'Training')
        tags(a,'RC_Practice')
        p=a.static_mesh_component
        p.set_mobility(u.ComponentMobility.MOVABLE)
        assert p.set_static_mesh(load('/Engine/BasicShapes/Plane' if key=='Ring' else art+'SM_RC2_'+key))
        p.set_collision_profile_name('NoCollision')
        p.set_cast_shadow(key!='Ring')
        a.set_actor_enable_collision(False)
        a.set_actor_rotation(R(0,0,yaw),False)
        a.set_actor_scale3d(V(size,size,size))
        p.set_mobility(u.ComponentMobility.STATIC)
        return p
    return piece
def alley(piece):
    # Close the alley sightlines beyond the back edge of the floor.
    piece('HouseRowGear',-440,-1315,-4,1.50)
    piece('HouseRowLoom',494,-1325,6,1.45)
def build():
    mat=ground()
    assert E.load_level('/Game/maps/RediitCampV2')
    aa={a.get_name():a for a in E.get_all_level_actors()}
    director,=[a for a in aa.values() if isinstance(a,u.ReditusHouseChallenge)]
    arena=director.get_editor_property('arena')
    assert arena==aa['EnemyNPC2_2'].get_editor_property('battle')
    director.modify()
    edit(director,rake=load(art+'F_RC2_HissRake'))
    for a in aa.values():
        if a.actor_has_tag('RC_Practice'):assert E.destroy_actor(a)
    place(arena,X,Y+212,3)
    world=E.get_editor_world()
    piece=yard_piece(world)
    # Combatants are centered near y=430. Nothing on the camera side of the ring.
    piece('Ring',-35,430,size=30.72,z=-3.5).set_material(0,mat)
    piece('HouseLongGear',-622,-428,8,1.12)
    piece('HouseRowHide',571,-489,-9,1.16)
    piece('HouseRowLoom',1105,-590,-12,1.22)
    piece('HouseRowKiln',-1210,-630,19,1.3)
    piece('StoneCistern',90,-1040,-6,1.25)
    alley(piece)
    piece('OreCart',-378,-345,0,.94)
    piece('Stores',294,-350,0,1.1)
    piece('Stores',475,-284,0,.76)
    piece('Laundry',70,-470,4,1.12)
    for side in (-1,1):
        piece('Rail',side*290,-239,0,1.03)
        piece('Rail',side*670,-143,side*27,1.08)
        piece('Rail',side*884,153,side*72,1.07)
        piece('Rail',side*944,546,90,1.02)
        piece('TrailLamp',side*99,-244,side*8,1.05)
        piece('TrailLamp',side*808,-28,-side*14,.97)
        piece('Stores',side*850,101,0,.8)
        piece('Scree',side*581,-110,side*25,.75)
        piece('Scrub1',side*506,-160,side*10,.72)
        piece('Scrub2',side*747,46,-side*9,.94)
    validate()
    assert E.save_current_level()
if __name__=='__main__':build()

