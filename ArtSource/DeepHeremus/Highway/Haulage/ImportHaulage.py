"""UE 4.27. Import the two props only, without modifying an existing asset or level."""
from pathlib import Path
import unreal as u

src=Path(__file__).resolve().parent
dest='/Game/Art/DeepHeremus/Highway'
L,M,S=u.EditorAssetLibrary,u.MaterialEditingLibrary,u.EditorStaticMeshLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
def cfg(o,**kw):
    for k,v in kw.items():o.set_editor_property(k,v)
    return o
def save(o):
    assert o.get_path_name().startswith(dest+'/')
    assert L.save_loaded_asset(o,False),o
def take(name,ext):
    if L.does_asset_exist(dest+'/'+name):return L.load_asset(dest+'/'+name)
    task=cfg(u.AssetImportTask(),automated=True,replace_existing=False,filename=str(src/(name+ext)),destination_path=dest,destination_name=name,save=False)
    if ext=='.fbx':
        opt=cfg(u.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_as_skeletal=False,import_textures=False,import_materials=False)
        cfg(opt.get_editor_property('static_mesh_import_data'),combine_meshes=True,convert_scene_unit=True,auto_generate_collision=False,
            one_convex_hull_per_ucx=True,generate_lightmap_u_vs=True,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        task.options=opt
    tools.import_asset_tasks([task])
    assert len(task.imported_object_paths)==1,task.imported_object_paths
    return L.load_asset(task.imported_object_paths[0])
def mat_for(id):
    name='M_DH_'+id
    if L.does_asset_exist(dest+'/'+name):
        return L.load_asset(dest+'/'+name)
    m=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    def node(n,x,y,**kw):return cfg(M.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y),**kw)
    def wire(a,out,b,s):assert M.connect_material_expressions(a,out,b,s)
    def put(a,out,s):assert M.connect_material_property(a,out,getattr(u.MaterialProperty,'MP_'+s)),s
    def amount(y,label,hi):
        return node('ScalarParameter',-720,y,parameter_name=label,default_value=1.,group='Surface detail',slider_min=0.,slider_max=hi)
    def sample(suffix,fmt,channel,y):
        n='T_DH_'+id+suffix
        t=take(n,'.png')
        cfg(t,filter=u.TextureFilter.TF_NEAREST,srgb=not suffix,compression_settings=getattr(u.TextureCompressionSettings,'TC_'+fmt),
            mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
        if suffix=='_N':cfg(t,lod_group=next(getattr(u.TextureGroup,g)for g in dir(u.TextureGroup)if g.replace('_','')=='TEXTUREGROUPWORLDNORMALMAP'))
        save(t)
        return node('TextureSample',-1000,y,texture=t,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+channel))
    paint=sample('','DEFAULT','COLOR',-540)
    orm=sample('_ORM','MASKS','MASKS',-196)
    normal=sample('_N','NORMALMAP','NORMAL',254)
    put(paint,'RGB','BASE_COLOR')
    put(orm,'G','ROUGHNESS');put(orm,'R','AMBIENT_OCCLUSION')
    metal=node('Multiply',-368,-163)
    wire(orm,'B',metal,'A');wire(amount(-292,'Exposed metal',1.),'',metal,'B')
    put(metal,'','METALLIC')
    mul=node('Custom',-362,284,description='Relief in tangent space',code='return normalize(float3(Surface.xy*clamp(Gain,0.,2.),max(.1,Surface.z)));',
        inputs=[cfg(u.CustomInput(),input_name=k) for k in ('Surface','Gain')],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    wire(normal,'RGB',mul,'Surface');wire(amount(481,'Relief Strength',2.),'',mul,'Gain')
    put(mul,'','NORMAL')
    M.recompile_material(m);save(m)
    return m
def main():
    for name,id,count in [('AirshipHauler','Hauler',4),('ScrapBarricade','Barricade',6)]:
        mat=mat_for(id)
        fname='SM_DH_'+name
        created=not L.does_asset_exist(dest+'/'+fname)
        ob=take(fname,'.fbx')
        if created:ob.set_material(0,mat)
        bounds=ob.get_bounds()
        actual=S.get_convex_collision_count(ob)
        u.log('HAUL import '+str((fname,str(bounds),actual,ob.get_material(0))))
        assert actual==count and ob.get_material(0)==mat
        if created:save(ob)
if __name__=='__main__':main()

