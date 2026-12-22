"""First import of the UE 4.27 Statue Square kit. Leaves existing assets and levels alone."""
import json, runpy, unreal as u
from pathlib import Path
here=Path(__file__).resolve().parent
base='/Game/Art/DeepHeremus/StatueTown'
dest=base+'/Modules'
api=runpy.run_path(str(here.parents[1]/'Highway/Haulage/ImportHaulage.py'))
take, save = api['take'], api['save']
take.__globals__.update(src=here,dest=dest)
L,S=api['L'],api['S']
manifest=json.loads((here/'Modules.json').read_text())

def check(mesh,material,name,info):
    assert mesh and mesh.get_material(0)==material,name
    assert S.get_convex_collision_count(mesh)==info[1],name
    bounds=mesh.get_bounding_box()
    actual=[b-a for a,b in zip(bounds.min.to_tuple(),bounds.max.to_tuple())]
    assert max(abs(a-b*100) for a,b in zip(actual,info[2]))<.3,(name,actual,info[2])

def build():
    mat=L.load_asset(base+'/M_DH_StatueSquare')
    assert mat
    for tag,info in manifest['meshes'].items():
        name='SM_DH_Kit_'+tag
        new=not L.does_asset_exist(dest+'/'+name)
        mesh=take(name,'.fbx')
        if new:
            mesh.set_material(0,mat)
            save(mesh)
        check(mesh,mat,tag,info)
    u.log('TOWN confirmed materials, dimensions and hulls for %d modules'%len(manifest['meshes']))
if __name__=='__main__':build()

