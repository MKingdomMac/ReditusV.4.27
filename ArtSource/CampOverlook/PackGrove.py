"""Consolidate the non-interactive forest when publishing the camp in staging."""
import unreal as u,runpy
from pathlib import Path
from collections import defaultdict
A=Path(__file__).resolve().parent
E,L,M=u.EditorLevelLibrary,u.EditorAssetLibrary,u.MaterialEditingLibrary
art='/Game/CampOverlook/Art/'
def log(*a):u.log('OBSERV '+' '.join(map(str,a)))
def bush_material():
    source='/Game/StaticMeshes/PrologueMeshes/HD2D3DPixelArtMeshes/Sprytile_Set_Town_01'
    def copy(path,name):
        return L.load_asset(art+name) if L.does_asset_exist(art+name) else L.duplicate_asset(path,art+name)
    parent=copy(source,'M_RC2_Bush')
    assert isinstance(parent,u.Material)
    parent.set_editor_property('used_with_instanced_static_meshes', True)
    M.recompile_material(parent)
    assert L.save_loaded_asset(parent, False)
    mi=copy(source+'_Inst','MI_RC2_Bush')
    assert isinstance(mi,u.MaterialInstanceConstant)
    M.set_material_instance_parent(mi,parent)
    M.update_material_instance(mi)
    assert mi.get_editor_property('parent')==parent
    assert L.save_loaded_asset(mi, False)
    return mi

def pack(world):
    assert Path(u.SystemLibrary.get_project_directory()).resolve()==Path('E:/ReditusBuilds/Observatory/Game')
    assert world.get_name()=='RediitCampOverlook'
    f=runpy.run_path(str(A/'Import.py'))
    f['import_kit']('Crown.json',False)
    parent=f['material']('Canopy')
    plane=L.load_asset(art+'SM_RC2_Crown')
    assert plane
    log('Crown',plane.get_bounding_box())
    mats={'GardenPear':parent}
    for kind in ('BluffOak','SaltPine','SilverBirch'):
        name='MI_RC2_'+kind
        m=L.load_asset(art+name) if L.does_asset_exist(art+name) else f['tools'].create_asset(name,art[:-1],u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
        assert m
        M.set_material_instance_parent(m,parent)
        M.set_material_instance_texture_parameter_value(m,'SpriteTexture',L.load_asset(art+'T_RC2_'+kind))
        M.update_material_instance(m)
        log('instance',kind,M.get_material_instance_texture_parameter_value(m,'SpriteTexture'))
        f['save'](m)
        mats[kind]=m
    bushes=bush_material()
    groups=defaultdict(list)
    aa=E.get_all_level_actors()
    tile,=[a for a in aa if isinstance(a,u.TileMapTerrainActor)]
    log('cells',len(tile.get_editor_property('occupied_blocks')))
    bank,=[a for a in aa if a.actor_has_tag('RC_Greenbank')]
    grid=runpy.run_path(str(A/'Grid.py'))
    replaced=[]
    for a in aa:
        if a.actor_has_tag('RC_Wind'):
            c=a.get_component_by_class(u.PaperFlipbookComponent)
            book=c.get_flipbook()
            kind=book.get_name().replace('F_RC2_','')
            if kind=='Animated_Tree2':
                # Keep the original project flipbook artwork with a fixed still pose.
                sprite=book.get_editor_property('key_frames')[0].get_editor_property('sprite')
                t=grid['spawn'](world,u.PaperSpriteActor,*a.get_actor_location().to_tuple(),a.get_actor_label()[5:],'Timberline/Trees')
                t.set_actor_transform(a.get_actor_transform(),False,True)
                p=t.get_component_by_class(u.PaperSpriteComponent)
                p.set_mobility(u.ComponentMobility.MOVABLE)
                p.set_sprite(sprite)
                p.set_material(0,parent)
                p.set_sprite_color(u.LinearColor(.54,.52,.46,1.0))
                p.set_collision_profile_name('NoCollision')
                p.set_mobility(u.ComponentMobility.STATIC)
                t.set_actor_enable_collision(False)
                t.set_editor_property('tags',['RC_StockStill'])
            else:
                groups[(kind,plane.get_path_name(),mats[kind].get_path_name())].append(a.get_name())
        elif a.actor_has_tag('RC_PrologueBush'):
            c=a.static_mesh_component
            mesh=c.get_editor_property('static_mesh')
            groups[(mesh.get_name(),mesh.get_path_name(),bushes.get_path_name())].append(a.get_name())
        else:continue
        replaced.append(a)
    assert len(groups)==7 and len(replaced)==343
    (Path(u.SystemLibrary.get_project_saved_directory()).resolve()/'PackGrove.txt').write_text('\n'.join(' '.join([*key,*names]) for key,names in groups.items()))
    u.SystemLibrary.execute_console_command(world,'Camp.PackGrove')
    batches=bank.get_components_by_class(u.InstancedStaticMeshComponent)
    counts={b.get_name():b.get_instance_count() for b in batches}
    log('batch',counts)
    assert counts=={k[0]:len(v) for k,v in groups.items()}
    for a in replaced:assert E.destroy_actor(a)
    log('packed',len(replaced),len(E.get_all_level_actors()))
    assert u.EditorLoadingAndSavingUtils.save_map(world,'/Game/maps/RediitCampV2')
    log('PERF SAVED',world.get_path_name())

