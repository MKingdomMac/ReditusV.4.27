"""Update just the western landscape material. Leave map and instance edits in memory."""
from pathlib import Path
import unreal as u
E=u.EditorLevelLibrary
L=u.EditorAssetLibrary
M=u.MaterialEditingLibrary
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
D='/Game/Art/Heremus/WestWorks/Landscape/'
def update():
    assert E.get_editor_world().get_name()=='Heremus' and not E.get_pie_worlds(False)
    field=L.load_asset(D+'M_Reditus_FieldWest')
    inst=L.load_asset(D+'MI_Field_HeremusMine')
    assert inst.get_editor_property('parent')==field
    land=next(a for a in E.get_all_level_actors() if a.get_name()=='Landscape_1')
    assert land.get_editor_property('landscape_material')==inst
    node=M.get_material_property_input_node(field,u.MaterialProperty.MP_BASE_COLOR)
    assert isinstance(node,u.MaterialExpressionCustom)
    code=(ROOT/'ArtSource/WestWorks/Field.hlsl').read_text(encoding='utf-8-sig').strip()
    before=node.get_editor_property('code').strip().replace('\r','')
    assert 'CliffGain' in before and 'GroundCm' in before and 'FieldNormal' in before
    dirty=lambda:sorted(o.get_name() for o in u.EditorLoadingAndSavingUtils.get_dirty_map_packages())
    prior=dirty()
    u.log('CLIFFFIX start '+str(prior))
    if code!=before:
        with u.ScopedEditorTransaction('Stabilize Heremus cliff projection'):
            field.modify()
            node.modify()
            node.set_editor_property('code',code)
            M.recompile_material(field)
    assert node.get_editor_property('code').strip().replace('\r','')==code
    assert L.save_loaded_asset(field,False)
    assert land.get_editor_property('landscape_material')==inst
    u.log('CLIFFFIX saved '+field.get_path_name()+' map dirty before/after '+str((prior,dirty())))
if __name__=='__main__':update()
