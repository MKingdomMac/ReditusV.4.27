"""Regenerate the separately placeable halves using Blender in background mode.
Use equal rotations and scales with origins at +/-268 cm along the barricade
axis to reconstruct the original gate. All geometry and UVs come from Haulage.
"""
from pathlib import Path
source=Path(__file__).with_name('Haulage.py')
text=source.read_text('utf-8-sig')
exec(compile(text.split('barricade=build()')[0].replace('hauler=build()',''),str(source),'exec'))
vs,fs,uv,cols=verts,faces,uvs,colliders
assert all(all(vs[i][0]*vs[f[0]][0]>0 for i in f) for f in fs)
assert len(cols)==6
for sign,side in [(-1,'Left'),(1,'Right')]:
    begin('ScrapBarricade_'+side,.01)
    index={i:j for j,i in enumerate(i for i,v in enumerate(vs) if v[0]*sign>0)}
    verts=[(vs[i][0]-sign*2.68,vs[i][1],vs[i][2]) for i in index]
    uvs=[uv[i] for i in index]
    faces=[tuple(index[i] for i in f) for f in fs if f[0] in index]
    colliders=[(pt-V((268*sign,0,0)),sizes) for pt,sizes in cols if pt.x*sign>0]
    assert len(colliders)==3
    build()
