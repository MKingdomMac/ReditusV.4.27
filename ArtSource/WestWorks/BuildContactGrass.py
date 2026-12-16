"""Make a western instance of the project's player-reactive foliage graph."""
import unreal as u
D='/Game/Art/Heremus/WestWorks/Refit'
L,M=u.EditorAssetLibrary,u.MaterialEditingLibrary
MP=u.MaterialProperty
def setprops(o,**props):
    for k,v in props.items():o.set_editor_property(k,v)
    return o
def load(p):
    v=L.load_asset(p)
    assert v,p
    return v
def build():
    # This master contains the existing C++ PlayerContact WPO connection.
    original='/Game/StaticMeshes/HeremusFoliage/T_HeremusFoliage1_Mat'
    name='M_WW_ContactGrass'
    p=D+'/'+name
    mat=load(p) if L.does_asset_exist(p) else L.duplicate_asset(original,p)
    assert mat
    names=[str(n) for n in M.get_scalar_parameter_names(mat)]
    u.log('WESTART bend parameters '+str(names))
    assert {'Player Bend Radius','Player Bend Distance'}<=set(names)
    def node(ty,x,y,**kw):return setprops(M.create_material_expression(mat,getattr(u,'MaterialExpression'+ty),x,y),**kw)
    def prop(e,attr,out=''):assert M.connect_material_property(e,out,attr)
    if not 'Dry Mask' in [str(n) for n in M.get_texture_parameter_names(mat)]:
        base=M.get_material_property_input_node(mat,MP.MP_BASE_COLOR)
        if isinstance(base,u.MaterialExpressionTextureSampleParameter2D):
            base.modify()
            setprops(base,texture=load(D+'/T_WW_DryGrass'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        else:
            base=node('TextureSampleParameter2D',-760,-300,parameter_name='Blades',texture=load(D+'/T_WW_DryGrass'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        prop(base,MP.MP_BASE_COLOR,'RGB')
        mask=node('TextureSampleParameter2D',-755,310,parameter_name='Dry Mask',texture=load(D+'/T_WW_DryGrass_Mask'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        prop(mask,MP.MP_OPACITY_MASK,'R')
        prop(node('Constant',-240,30,r=1.),MP.MP_ROUGHNESS)
        setprops(mat,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.49)
        M.recompile_material(mat)
        assert L.save_loaded_asset(mat,False)
    mi='MI_WW_DryGrass'
    if not L.does_asset_exist(D+'/'+mi):
        inst=u.AssetToolsHelpers.get_asset_tools().create_asset(mi,D,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
        M.set_material_instance_parent(inst,mat)
        for n,val in [('Player Bend Radius',77.),('Player Bend Distance',11.)]:
            M.set_material_instance_scalar_parameter_value(inst,n,val)
            assert abs(M.get_material_instance_scalar_parameter_value(inst,n)-val)<.01
        M.update_material_instance(inst)
        assert L.save_loaded_asset(inst,False)
    u.log('WESTART contact ready '+str(M.get_texture_parameter_names(mat)))
if __name__=='__main__':build()
