"""Create a new western field material in Unreal 4.27 from Reditus textures."""
from pathlib import Path
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
DIR = '/Game/Art/Heremus/WestWorks/Landscape'
L, M = u.EditorAssetLibrary, u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
LAYERS = ['pathblend','MountainTopBlend','MountainSideBlend','MountainEdge','MountainSideYZ',
          'MoutainPathBlendAutoXZ','MoutainEdgeXZ','MoutainTopBlendAutoXZ','MountainEdgeYZAuto']
NAME = 'M_Reditus_FieldWest'
INSTANCE = 'MI_Field_HeremusMine'

def configure(obj, **props):
    for k, v in props.items():
        obj.set_editor_property(k, v)
    return obj

def texture(path, new_name=None):
    src = path if path.startswith('/Game/') else '/Game/textures/'+path
    tex = L.load_asset(src)
    assert tex, src
    if new_name:
        dest = DIR+'/'+new_name
        if L.does_asset_exist(dest):
            return L.load_asset(dest)
        tex = L.duplicate_asset(src, dest)
        configure(tex, mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
                  filter=u.TextureFilter.TF_DEFAULT)
        assert L.save_loaded_asset(tex, False)
    return tex

def build():
    assert not L.does_asset_exist(DIR+'/'+NAME), 'Already built. Edit the instance or use a new destination.'
    m = tools.create_asset(NAME, DIR, u.Material, u.MaterialFactoryNew())
    configure(m, blend_mode=u.BlendMode.BLEND_MASKED, tangent_space_normal=False)
    def node(name, x, y, **props):
        return configure(M.create_material_expression(m, getattr(u,'MaterialExpression'+name), x,y), **props)
    params = {'P':node('WorldPosition',-1800,-950)}
    for i, label in enumerate(LAYERS):
        params['L'+str(i)]=node('LandscapeLayerSample',-1800,-735+i*135,parameter_name=label)
    for i,(key,label,default) in enumerate([
        ('GroundCm','Tile Size (cm)',200),('WallCm','Wall Size (cm)',254),
        ('Angle','Ground Rotation (degrees)',0),('PixelGrid','Pixels Per Tile',128),
        ('ChipCm','Edge Cell (cm)',6),('Jagged','Jagged Edges',.23),
        ('ReliefBias','Luma Relief Bias',.14),('AutoCliff','Auto Cliff',1),
        ('SlopeZ','Cliff Normal Z',.62),('CliffGain','Cliff Brightness',1.13),
        ('FootZ','Foot Z (cm)',-300),('RiseCm','Rise (cm)',600),
        ('ShadeFoot','Shadow At Foot',.19),('BumpAmount','Normal Strength',.52),('WestLimit','Keep Original East Of X',-8500),('RoughControl','Roughness',.91)]):
        params[key]=node('ScalarParameter',-1420,-990+145*i,parameter_name=label,
                         default_value=float(default),group='Projection' if i<4 else ('Edges' if i<9 else 'Shading'))
    base = 'HeremusMapTexture/'
    for i,(key,title,col,norm,copy) in enumerate([
        ('Road','Tile','MountainMapTexture/T_MountainGround','/Game/Art/Heremus/WestWorks/T_WW_GroundNormal',None),
        ('Top','Shelf',base+'T_CliffTopAlbedo',base+'Normals/T_CliffTop_Normal','T_Field_Shelf'),
        ('Edge','Gravel',base+'T_Pathbase',base+'Normals/T_Pathbase_Normal','T_Field_Gravel'),
        ('Rock','Cliff',base+'T_MountainBase',base+'Normals/T_MountainBaseNormal',None)]):
        for j,tex in enumerate([texture(col,copy),texture(norm)]):
            typ = u.MaterialSamplerType.SAMPLERTYPE_NORMAL if j else u.MaterialSamplerType.SAMPLERTYPE_COLOR
            params[key+('Norm' if j else 'Tex')]=node('TextureObjectParameter',-1060,-1000+265*(2*i+j),
                parameter_name=title+('Normal' if j else 'Albedo'),group='Sources',texture=tex,sampler_type=typ)
    ft = u.CustomMaterialOutputType.CMOT_FLOAT3
    sh = node('Custom',-580,-920,description='Painted world field',output_type=ft,
              additional_outputs=[configure(u.CustomOutput(),output_name='FieldNormal',output_type=ft), configure(u.CustomOutput(),output_name='RoughOut',output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)],
              inputs=[configure(u.CustomInput(),input_name=k) for k in params],
              code=(ROOT/'ArtSource/WestWorks/Field.hlsl').read_text(encoding='utf-8-sig'))
    for key,value in params.items():
        assert M.connect_material_expressions(value,'',sh,key),key
    MP = u.MaterialProperty
    assert M.connect_material_property(sh,'return',MP.MP_BASE_COLOR)
    assert M.connect_material_property(sh,'FieldNormal',MP.MP_NORMAL)
    assert M.connect_material_property(node('LandscapeVisibilityMask',-560,410),'',MP.MP_OPACITY_MASK)
    assert M.connect_material_property(sh,'RoughOut',MP.MP_ROUGHNESS)
    M.recompile_material(m)
    assert L.save_loaded_asset(m,False)
    inst=tools.create_asset(INSTANCE,DIR,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(inst,m)
    M.update_material_instance(inst)
    assert L.save_loaded_asset(inst,False)
    u.log('WESTART Field built '+str(inst.get_path_name()))

if __name__=='__main__':
    build()
