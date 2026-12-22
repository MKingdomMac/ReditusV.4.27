"""Create projected cart tracks and local lantern trim. Reuses the QuickSand cableway atlas."""
from pathlib import Path
import json,runpy
import unreal as u
src=Path(__file__).resolve().parent
api=runpy.run_path(str(src/'ImportBend.py'))
dest,tools,L,M,cfg,save=[api[k] for k in ('dest','tools','L','M','cfg','save')]
def material(name,**kw):
    m=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    return cfg(m,**kw)
def node(m,kind,x,y,**kw):
    return cfg(M.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**kw)
def finish(m):
    M.recompile_material(m)
    save(m)
    u.log('BEND '+m.get_path_name())

def tracks():
    name='M_DH_CartTracks'
    if L.does_asset_exist(dest+'/'+name):return
    db=next(getattr(u.DecalBlendMode,x) for x in dir(u.DecalBlendMode) if x.replace('_','').lower()=='dbmdbuffercolor')
    m=material(name,material_domain=u.MaterialDomain.MD_DEFERRED_DECAL,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,decal_blend_mode=db)
    pos=node(m,'WorldPosition',-950,-140)
    route=json.loads((src/'Trail.json').read_text())['route']
    assert len(route)==41
    coords=','.join('float3(%.2f,%.2f,%.2f)'%(x,y,s) for s,x,y in route)
    code='const float3 routePts[41]={'+coords+'};\n'+(src/'Projection.hlsl').read_text()
    fx=node(m,'Custom',-700,-140,description='Sand track along the cableway',output_type=u.CustomMaterialOutputType.CMOT_FLOAT4,inputs=[cfg(u.CustomInput(),input_name='WS')],code=code)
    assert M.connect_material_expressions(pos,'',fx,'WS')
    for a in [False,True]:
        mask=node(m,'ComponentMask',-345,140 if a else -140,r=not a,g=not a,b=not a,a=a)
        assert M.connect_material_expressions(fx,'',mask,'')
        assert M.connect_material_property(mask,'',u.MaterialProperty.MP_OPACITY if a else u.MaterialProperty.MP_BASE_COLOR)
    finish(m)

def lanterns():
    name='M_DH_BendBrass'
    if L.does_asset_exist(dest+'/'+name):return
    m=material(name,two_sided=True)
    uv=node(m,'TextureCoordinate',-900,-390)
    col=node(m,'TextureSample',-900,-190,texture=L.load_asset('/Game/Art/QuickSand/T_QS_Cableway'))
    norm=node(m,'TextureSample',-900,230,texture=L.load_asset('/Game/Art/QuickSand/T_QS_Cableway_N'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    fx=node(m,'Custom',-426,-240,description='Green glass and reflected amber light',output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,inputs=[cfg(u.CustomInput(),input_name=k) for k in ('Raw','ColorTex')],code="""float2 p=Raw*256.;
float lit=step(177.,p.x)*step(p.x,213.)*step(2.,p.y)*step(p.y,52.);
return ColorTex.rgb*float3(.39,.33,.27)+lit*ColorTex.g*float3(3.4,6.6,3.8);""")
    assert M.connect_material_expressions(uv,'',fx,'Raw')
    assert M.connect_material_expressions(col,'RGB',fx,'ColorTex')
    assert M.connect_material_property(fx,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert M.connect_material_property(col,'RGB',u.MaterialProperty.MP_BASE_COLOR)
    assert M.connect_material_property(norm,'RGB',u.MaterialProperty.MP_NORMAL)
    finish(m)
if __name__=='__main__':
    tracks()
    lanterns()
