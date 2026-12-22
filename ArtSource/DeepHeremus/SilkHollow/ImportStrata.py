"""Import only Silk Hollow's cavern meshes and materials. Run in an Unreal 4.27 working copy."""
from pathlib import Path
import json
import unreal as u
src=Path(__file__).resolve().parent
dest='/Game/Art/DeepHeremus/SilkHollow'
L,M,S=u.EditorAssetLibrary,u.MaterialEditingLibrary,u.EditorStaticMeshLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
def cfg(o,**kw):
    for k,v in kw.items():o.set_editor_property(k,v)
    return o
def save(o):
    assert o.get_path_name().startswith(dest+'/')
    assert L.save_loaded_asset(o,False),o
def take(name,ext):
    task=cfg(u.AssetImportTask(),automated=True,replace_existing=True,filename=str(src/(name+ext)),destination_path=dest,destination_name=name,save=False)
    if ext=='.fbx':
        opt=cfg(u.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_as_skeletal=False,import_textures=False,import_materials=False)
        cfg(opt.get_editor_property('static_mesh_import_data'),combine_meshes=True,convert_scene_unit=True,auto_generate_collision=False,
            one_convex_hull_per_ucx=True,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        task.options=opt
    tools.import_asset_tasks([task])
    assert len(task.imported_object_paths)==1,task.imported_object_paths
    return L.load_asset(task.imported_object_paths[0])

def material(id,refresh_color=True):
    name='M_DH_Silk'+id
    if L.does_asset_exist(dest+'/'+name):
        m=L.load_asset(dest+'/'+name)
        M.delete_all_material_expressions(m)
    else:
        m=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    cfg(m,used_with_instanced_static_meshes=True)
    def sample(suffix,fmt,channel,y):
        name='T_DH_Silk'+id+suffix
        t=take(name,'.png') if suffix or refresh_color else L.load_asset(dest+'/'+name)
        cfg(t,filter=u.TextureFilter.TF_NEAREST,srgb=not suffix,compression_settings=getattr(u.TextureCompressionSettings,'TC_'+fmt),
            mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,address_x=u.TextureAddress.TA_WRAP,address_y=u.TextureAddress.TA_WRAP)
        if suffix=='_N':cfg(t,lod_group=next(getattr(u.TextureGroup,g)for g in dir(u.TextureGroup)if g.replace('_','')=='TEXTUREGROUPWORLDNORMALMAP'))
        if suffix or refresh_color:save(t)
        return cfg(M.create_material_expression(m,u.MaterialExpressionTextureSample,-790,y),
            texture=t,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+channel))
    paint=sample('','DEFAULT','COLOR',-365)
    orm=sample('_ORM','MASKS','MASKS',-35)
    normal=sample('_N','NORMALMAP','NORMAL',310)
    if id=='Shale':
        assert M.connect_material_property(paint,'RGB',u.MaterialProperty.MP_BASE_COLOR)
    else:
        # Dry clay. Limit the wide highlights without flattening the relief.
        dry=cfg(M.create_material_expression(m,u.MaterialExpressionMultiply,-400,-365),const_b=.76)
        assert M.connect_material_expressions(paint,'RGB',dry,'A')
        assert M.connect_material_property(dry,'',u.MaterialProperty.MP_BASE_COLOR)
        spec=cfg(M.create_material_expression(m,u.MaterialExpressionConstant,-400,-172),r=.035)
        assert M.connect_material_property(spec,'',u.MaterialProperty.MP_SPECULAR)
    for n,c,s in [(orm,'R','AMBIENT_OCCLUSION'),(orm,'G','ROUGHNESS'),(orm,'B','METALLIC'),(normal,'RGB','NORMAL')]:
        assert M.connect_material_property(n,c,getattr(u.MaterialProperty,'MP_'+s)),s
    M.recompile_material(m)
    save(m)
    return m

def cap_material(t,n):
    """A single Paper2D material. Slot zero reads the current sprite's own normal map."""
    name='M_DH_SilkLanterns'
    if L.does_asset_exist(dest+'/'+name):
        m=L.load_asset(dest+'/'+name)
        M.delete_all_material_expressions(m)
    else:
        m=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    cfg(m,blend_mode=u.BlendMode.BLEND_MASKED,two_sided=True,tangent_space_normal=True)
    def node(cls,x,y,**kwargs):
        return cfg(M.create_material_expression(m,cls,x,y),**kwargs)
    color=node(u.MaterialExpressionSpriteTextureSampler,-1080,-330,
               texture=t,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    normal=node(u.MaterialExpressionSpriteTextureSampler,-470,500,
                texture=n,sample_additional_textures=True,additional_slot_index=0,
                slot_display_name='Tangent normal',sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    vertex=node(u.MaterialExpressionVertexColor,-1080,0)
    pigment=node(u.MaterialExpressionMultiply,-770,-240)
    assert M.connect_material_expressions(color,'RGB',pigment,'A')
    assert M.connect_material_expressions(vertex,'',pigment,'B')
    assert M.connect_material_property(color,'A',u.MaterialProperty.MP_OPACITY_MASK)
    assert M.connect_material_property(normal,'RGB',u.MaterialProperty.MP_NORMAL)
    # Keep an emissive contribution for the warm pixels even in the darker passages.
    for prop,weight,y in [(u.MaterialProperty.MP_BASE_COLOR,.38,-300),
                          (u.MaterialProperty.MP_EMISSIVE_COLOR,.76,-100)]:
        gain=node(u.MaterialExpressionMultiply,-470,y,const_b=weight)
        assert M.connect_material_expressions(pigment,'',gain,'A')
        assert M.connect_material_property(gain,'',prop)
    for prop,value,y in [(u.MaterialProperty.MP_ROUGHNESS,.97,120),
                         (u.MaterialProperty.MP_SPECULAR,.035,300)]:
        c=node(u.MaterialExpressionConstant,-440,y,r=value)
        assert M.connect_material_property(c,'',prop)
    M.recompile_material(m)
    save(m)
    return m

def import_caps(refresh_color=True):
    """One transparent 64 px texture and one native Paper2D sprite per cluster."""
    mat=None
    for kind in ('Lantern','Bells','Honey'):
        name='DH_Silk'+kind
        t=take('T_'+name,'.png') if refresh_color else L.load_asset(dest+'/T_'+name)
        cfg(t,filter=u.TextureFilter.TF_NEAREST,srgb=True,
            compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
            mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
            address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
        if refresh_color:save(t)
        n=take('T_'+name+'_N','.png')
        cfg(n,filter=u.TextureFilter.TF_NEAREST,srgb=False,compression_settings=u.TextureCompressionSettings.TC_NORMALMAP,
            mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
        save(n)
        if mat is None:mat=cap_material(t,n)
        path=dest+'/S_'+name
        sp=L.load_asset(path) if L.does_asset_exist(path) else tools.create_asset('S_'+name,dest,u.PaperSprite,u.PaperSpriteFactory())
        assert isinstance(sp,u.PaperSprite)
        cfg(sp,source_texture=t,source_uv=u.Vector2D(0,0),source_dimension=u.Vector2D(64,64),
            sprite_collision_domain=u.SpriteCollisionMode.NONE,
            pixels_per_unreal_unit=.55,pivot_mode=u.SpritePivotMode.BOTTOM_CENTER,
            additional_source_textures=[n],default_material=mat)
        save(sp)
        u.log('SILK Paper2D '+sp.get_path_name())

def run(import_materials=True):
    layout=json.loads((src/'Layout.json').read_text())
    materials={k:material(k) if import_materials else L.load_asset(dest+'/M_DH_Silk'+k) for k in layout['surfaces']+['Shale']}
    import_caps()
    for tag,(tris,hulls,dims) in layout['meshes'].items():
        obj=take('SM_DH_'+tag,'.fbx')
        mat=(L.load_asset('/Game/Art/DeepHeremus/StatueTown/M_DH_StatueSquare') if tag=='Silk_Weir'
            else materials['Earth' if tag[5:] in layout['slopes'] else 'Shale'])
        assert mat and obj
        if tag[5:] in layout['slopes']:
            # Adjacent floor prisms must not self-occlude at every cell boundary.
            settings=S.get_lod_build_settings(obj,0)
            settings.set_editor_property('distance_field_resolution_scale',0.)
            S.set_lod_build_settings(obj,0,settings)
        obj.set_material(0,mat)
        save(obj)
        bounds=obj.get_bounds().box_extent.to_tuple()
        u.log('SILK mesh '+str((tag,S.get_convex_collision_count(obj),bounds)))
        assert obj.get_material(0)==mat and S.get_convex_collision_count(obj)==hulls,tag
        assert all(abs(a-50*b)<.35 for a,b in zip(bounds,dims)),tag
    u.log('SILK loaded tiles')
