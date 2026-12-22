"""UE 4.27. First import only. Reimport individual FBXs in the editor for subsequent revisions."""
from pathlib import Path
import unreal as u, json, runpy
src=Path(__file__).resolve().parent
dest='/Game/Art/DeepHeremus/StatueTown'
api=runpy.run_path(str(src.parent/'Highway/Haulage/ImportHaulage.py'))
take=api['take'];save=api['save']
take.__globals__.update(src=src,dest=dest)
L,M,S=api['L'],api['M'],api['S']
def build():
    mat=api['mat_for']('StatueSquare')
    meshes=json.loads((src/'Meshes.json').read_text())
    meshes.update(json.loads((src/'Coupe.json').read_text()))
    for tag,(count,coll,dims) in meshes.items():
        fname='SM_DH_'+tag
        created=not L.does_asset_exist(dest+'/'+fname)
        mesh=take(fname,'.fbx')
        if created:mesh.set_material(0,mat)
        actual=S.get_convex_collision_count(mesh)
        u.log('TOWN '+str((tag,count,coll,actual,S.get_number_verts(mesh,0))))
        assert actual==coll and mesh.get_material(0)==mat
        if created:save(mesh)
if __name__=='__main__':build()
