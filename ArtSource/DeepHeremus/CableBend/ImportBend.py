"""Run with Unreal 4.27 Python after exporting Bend.py, only writes the CableBend assets."""
from pathlib import Path
import runpy
import unreal as u
src=Path(__file__).resolve().parent
dest='/Game/Art/DeepHeremus/CableBend'
tools=u.AssetToolsHelpers.get_asset_tools()
L,M=u.EditorAssetLibrary,u.MaterialEditingLibrary
shared=runpy.run_path(str(src.parent/'Highway/Haulage/ImportHaulage.py'))
take,save,cfg=[shared[k] for k in ('take','save','cfg')]
take.__globals__.update(src=src,dest=dest)

def dust():
    name='MI_DH_BendDust'
    if L.does_asset_exist(dest+'/'+name):return L.load_asset(dest+'/'+name)
    parent=L.load_asset('/Game/Art/DeepHeremus/Sirocco/M_DH_Sandfront')
    mi=tools.create_asset(name,dest,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mi,parent)
    for k,v in [('Lightning',0.),('Thickness',.94),('Wind',.72),('Sunlight',1.08)]:
        M.set_material_instance_scalar_parameter_value(mi,k,v)
    M.update_material_instance(mi)
    save(mi)
    return mi

def main():
    mat=L.load_asset('/Game/Art/QuickSand/M_QS_Cableway')
    assert mat
    mesh=take('SM_DH_BendLine','.fbx')
    if mesh.get_material(0)!=mat:
        mesh.set_material(0,mat)
        save(mesh)
    u.log('BEND '+mesh.get_path_name())
    u.log('BEND '+dust().get_path_name())
if __name__=='__main__':main()
