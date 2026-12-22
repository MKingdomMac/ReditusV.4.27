"""Unreal 4.27, initial import only. Uses existing Magicia paint and normals."""
from pathlib import Path
import runpy, unreal as u
src=Path(__file__).resolve().parent
api=runpy.run_path(str(src.parent/'Haulage/ImportHaulage.py'))
take=api['take']
take.__globals__['src']=src
L,M,S=api['L'],api['M'],api['S']
cfg,save,dest=api['cfg'],api['save'],api['dest']
def build():
    prefix='/Game/Art/DeepHeremus/MagiciaTower/T_DH_MagiciaTower'
    mat='M_DH_FallenTower'
    if not L.does_asset_exist(dest+'/'+mat):
        orm=take('T_DH_FallenTower_ORM','.png')
        cfg(orm,filter=u.TextureFilter.TF_NEAREST,srgb=False,compression_settings=u.TextureCompressionSettings.TC_MASKS,
            address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
        save(orm)
        m=api['tools'].create_asset(mat,dest,u.Material,u.MaterialFactoryNew())
        def node(n,x,y,**kw):return cfg(M.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y),**kw)
        def wire(a,out,b,s):assert M.connect_material_expressions(a,out,b,s)
        def put(a,out,s):assert M.connect_material_property(a,out,getattr(u.MaterialProperty,'MP_'+s))
        def gain(name,y,hi):return node('ScalarParameter',-640,y,parameter_name=name,default_value=1.,group='Surface detail',slider_min=0.,slider_max=hi)
        def tex(t,s,y):
            assert t
            return node('TextureSample',-1030,y,texture=t,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+s))
        col=tex(L.load_asset(prefix),'COLOR',-580)
        mix=tex(orm,'MASKS',-236)
        n=tex(L.load_asset(prefix+'_N'),'NORMAL',230)
        put(col,'RGB','BASE_COLOR');put(mix,'G','ROUGHNESS');put(mix,'R','AMBIENT_OCCLUSION')
        k=node('Multiply',-305,-127)
        wire(mix,'B',k,'A');wire(gain('Exposed metal',-261,1.),'',k,'B');put(k,'','METALLIC')
        relief=node('Custom',-330,283,description='Relief in tangent space',
           code='return normalize(float3(Surface.xy*clamp(Gain,0.,2.),max(.1,Surface.z)));',
           inputs=[cfg(u.CustomInput(),input_name=j) for j in ('Surface','Gain')],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        wire(n,'RGB',relief,'Surface');wire(gain('Relief Strength',477,2.),'',relief,'Gain');put(relief,'','NORMAL')
        M.recompile_material(m);save(m)
    else:m=L.load_asset(dest+'/'+mat)
    name='SM_DH_FallenTower'
    created=not L.does_asset_exist(dest+'/'+name)
    obj=take(name,'.fbx')
    if created:obj.set_material(0,m)
    assert S.get_convex_collision_count(obj)==6
    assert obj.get_material(0)==m
    if created:save(obj)
    u.log('FALL imported '+str(obj.get_bounds()))
if __name__=='__main__':build()

