"""Refresh the Reditus field projection and connect dry-grass meshes to local player contact."""
from pathlib import Path
import unreal as u
L,M=u.EditorAssetLibrary,u.MaterialEditingLibrary
E=u.EditorLevelLibrary
D='/Game/Art/Heremus/WestWorks'
R=D+'/Refit'
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
def run():
    assert E.get_editor_world().get_name()=='Heremus' and not E.get_pie_worlds(False)
    u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([R],True)
    mi=L.load_asset(R+'/MI_WW_DryGrass')
    assert mi and M.get_material_instance_scalar_parameter_value(mi,'Player Bend Distance')==11
    for k,t in [('Texture1','T_WW_DryGrass'),('Dry Mask','T_WW_DryGrass_Mask')]:
        tx=M.get_material_instance_texture_parameter_value(mi,k)
        assert tx and tx.get_name()==t,(k,tx)
    field=L.load_asset(D+'/Landscape/M_Reditus_FieldWest')
    node=M.get_material_property_input_node(field,u.MaterialProperty.MP_BASE_COLOR)
    assert isinstance(node,u.MaterialExpressionCustom)
    code=(ROOT/'ArtSource/WestWorks/Field.hlsl').read_text(encoding='utf-8-sig').strip()
    if code!=node.get_editor_property('code').strip():
        field.modify()
        node.modify()
        node.set_editor_property('code',code)
        M.recompile_material(field)
    assert L.save_loaded_asset(field,False)
    u.log('WESTART projection refreshed')
    for i in (1,2):
        mesh=L.load_asset(R+'/SM_WW_DryGrass'+str(i))
        mesh.modify()
        mesh.set_material(0,mi)
        assert L.save_loaded_asset(mesh,False)
    count=0
    for a in E.get_all_level_actors():
        if a.get_actor_label().startswith('WW scree ') and 'DryGrass' in a.get_actor_label():
            c=a.static_mesh_component
            if c.get_material(0)!=mi:
                c.modify()
                c.set_material(0,mi)
            assert c.get_material(0)==mi
            assert c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
            count+=1
    u.log('WESTART grass contact applied to '+str(count))
if __name__=='__main__':run()
