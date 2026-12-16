"""Build the West Works refit assets without opening or writing a level."""
from pathlib import Path
import unreal as u
import json
W=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Temp/WestWorks'
D='/Game/Art/Heremus/WestWorks'
DEST=D+'/Refit'
L=u.EditorAssetLibrary
M=u.MaterialEditingLibrary
S=u.EditorStaticMeshLibrary
A=u.AssetToolsHelpers.get_asset_tools()
def cfg(o,**props):
    for k,v in props.items():o.set_editor_property(k,v)
    return o
def load(path):
    o=L.load_asset(path)
    assert o,path
    return o
def save(o):
    assert L.save_loaded_asset(o,False)
    u.log('WESTART saved '+o.get_path_name())
def create(name,ext):
    target=DEST+'/'+name
    refresh=name in ('SM_WW_OreMill','SM_WW_Foundry') and L.does_asset_exist(target)
    if L.does_asset_exist(target) and not refresh:return load(target)
    t=cfg(u.AssetImportTask(), automated=True,replace_existing=refresh,replace_existing_settings=refresh,filename=str(W/(name+ext)),destination_path=DEST,destination_name=name,save=False)
    if ext=='.fbx':
        ui=cfg(u.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
               import_as_skeletal=False,import_textures=False,import_materials=False)
        cfg(ui.get_editor_property('static_mesh_import_data'),combine_meshes=True,convert_scene_unit=True,auto_generate_collision=False,
            generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
        t.options=ui
    A.import_asset_tasks([t])
    assert t.imported_object_paths,name
    return load(target)
def build_mat(tag,leaf=False,arch=False):
    name='M_WW_'+tag
    if L.does_asset_exist(DEST+'/'+name):return load(DEST+'/'+name)
    textures=[]
    for suf in ([''] if leaf else ['','_RME'] if arch else ['','_RME','_N']):
        label=('T_WestWorks' if arch else 'T_WW_'+tag)+suf
        tx=create(label,'.png')
        if leaf:
            cfg(tx,compression_settings=u.TextureCompressionSettings.TC_DEFAULT,srgb=True,filter=u.TextureFilter.TF_NEAREST,
                mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
        else:
            old=load(D+'/'+label)
            for k in ('compression_settings','srgb','lod_group','filter','address_x','address_y'):
                tx.set_editor_property(k,old.get_editor_property(k))
            cfg(tx,mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
        save(tx)
        textures.append(tx)
    m=A.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    if leaf:cfg(m,two_sided=True)
    def put(node,out,attr):assert M.connect_material_property(node,out,getattr(u.MaterialProperty,'MP_'+attr))
    for j,tex in enumerate(textures):
        k=['COLOR','MASKS','NORMAL'][j]
        o=cfg(M.create_material_expression(m,u.MaterialExpressionTextureSample,-650,j*322-420),texture=tex,
            sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+k))
        if not j:put(o,'RGB','BASE_COLOR')
        if j==1:
            put(o,'R','ROUGHNESS')
            put(o,'G','METALLIC')
        if j==2:put(o,'RGB','NORMAL')
    if leaf:put(cfg(M.create_material_expression(m,u.MaterialExpressionConstant,-450,40),r=.93),'','ROUGHNESS')
    M.recompile_material(m)
    save(m)
    return m

def crawler():
    name='M_WW_CrawlerSteel'
    if L.does_asset_exist(DEST+'/'+name):return load(DEST+'/'+name)
    m=A.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    base='/Game/StaticMeshes/Heremus_SM/MeshyAI/BullDozer/Meshy_AI_BullDozer_0804102119_texture'
    def node(n,x,y,**props):return cfg(M.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y),**props)
    pins={'ST':node('TextureCoordinate',-1130,-606),
          'Body':node('TextureObject',-1130,-386,texture=load(base+'_0'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR),
          'TreadN':node('TextureObject',-1130,-108,texture=load(base+'_normal'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL),
          'Steps':node('ScalarParameter',-1130,168,parameter_name='Atlas Grid',default_value=768.)}
    custom=node('Custom',-545,-310,description='Steel, paint and rubber',output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
        inputs=[cfg(u.CustomInput(),input_name=k) for k in pins],
        additional_outputs=[cfg(u.CustomOutput(),output_name=s,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(d))) for s,d in [('SurfaceN',3),('Wear',1),('Steel',1)]],
        code="""float2 uv=ST.xy, dx=ddx(uv), dy=ddy(uv);
float grid=max(64,Steps);
float2 p=lerp((floor(uv*grid)+.5)/grid,uv,smoothstep(.6,1.6,grid*max(length(dx),length(dy))));
float3 c=Texture2DSampleGrad(Body,BodySampler,p,dx,dy).rgb;
SurfaceN=UnpackNormalMap(Texture2DSampleGrad(TreadN,TreadNSampler,p,dx,dy));
float Y=dot(c,float3(.21,.72,.07));
float chroma=max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b));
float raw=saturate(1-chroma/max(.045,Y)*1.12)*smoothstep(.014,.14,Y);
Steel=lerp(.09,.78,raw);
Wear=lerp(.74,.34,raw);
float3 tint=lerp(float3(.86,.96,1.02),float3(.94,1.035,1.13),raw);
float3 sr=sqrt(saturate(lerp(Y.xxx,c,.86)*tint));
float3 ink=lerp(sr,floor(sr*21+.5)/21,.84);
return saturate(ink*ink);""")
    for k,v in pins.items():assert M.connect_material_expressions(v,'',custom,k)
    for s,p in [('return','BASE_COLOR'),('SurfaceN','NORMAL'),('Wear','ROUGHNESS'),('Steel','METALLIC')]:
        assert M.connect_material_property(custom,s,getattr(u.MaterialProperty,'MP_'+p))
    M.recompile_material(m)
    save(m)
    return m

def drygrass():
    import runpy
    for j,suf in enumerate(['','_Mask']):
        t=create('T_WW_DryGrass'+suf,'.png')
        cfg(t,filter=u.TextureFilter.TF_NEAREST,mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
            compression_settings=u.TextureCompressionSettings.TC_MASKS if j else u.TextureCompressionSettings.TC_DEFAULT,
            srgb=not j,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
        save(t)
    runpy.run_path(str(W.parents[2]/'ArtSource/WestWorks/BuildContactGrass.py'),run_name='__main__')
    return load(DEST+'/MI_WW_DryGrass')

def run():
    u.log('WESTART native '+str([s for s in dir(u) if 'InstancedStaticMesh' in s or 'FoliageActor' in s]))
    arch=build_mat('Masonry',arch=True)
    metal=build_mat('Machinery')
    tufts=build_mat('Scree',leaf=True)
    crawler()
    grass=drygrass()
    for item in json.loads((W/'kit.json').read_text()):
        name=item['name']
        key=name[6:]
        if key=='CrawlerConcept':continue
        shrub=key.startswith(('Scrub','Shale','DryGrass'))
        mat=grass if key.startswith("DryGrass") else tufts if shrub else arch if key in ('Portal','Foundry','OreMill','Rail') else metal
        obj=create(name,'.fbx')
        obj.set_material(0,mat)
        cfg(obj,light_map_coordinate_index=1,light_map_resolution=512 if item['tris']>11000 else 256 if item['tris']>3000 else 64 if shrub else 128)
        if not shrub:
            old=load(D+'/Meshes/'+name)
            b0=old.get_bounding_box()
            b=obj.get_bounding_box()
            delta=max(u.MathLibrary.vector_distance(b0.max,b.max),u.MathLibrary.vector_distance(b0.min,b.min))
            u.log('WESTART bounds '+name+' '+str(delta))
            assert delta<3,(name,delta)
            body=old.get_editor_property('body_setup')
            if body:
                if not obj.get_editor_property('body_setup'):S.add_simple_collisions(obj,u.ScriptingCollisionShapeType.BOX)
                target=obj.get_editor_property('body_setup')
                target.modify()
                target.set_editor_property('agg_geom',body.get_editor_property('agg_geom'))
        opts=S.get_lod_build_settings(obj,0)
        opts.set_editor_property('use_high_precision_tangent_basis',True)
        S.set_lod_build_settings(obj,0,opts)
        assert obj.get_material(0)==mat
        save(obj)
    u.log('WESTART imported refit')
if __name__=='__main__':run()
