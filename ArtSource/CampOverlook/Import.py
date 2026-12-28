"""Build materials and import the camp models in a staging project."""
from pathlib import Path
import unreal as u,json
root=Path(__file__).resolve().parent
dest='/Game/CampOverlook/Art'
L,M,S=u.EditorAssetLibrary,u.MaterialEditingLibrary,u.EditorStaticMeshLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
def log(*a):u.log('OBSERV '+' '.join(str(s) for s in a))
def setp(o,**props):
 for k,v in props.items():o.set_editor_property(k,v)
 return o
def enum(cls,n):
 key=next(k for k in dir(cls) if k.lower().replace('_','')==n.lower().replace('_',''))
 return getattr(cls,key)
def save(o):
 assert o.get_path_name().startswith(dest+'/')
 assert L.save_loaded_asset(o,False)
def paving_texture():
 # The three grayscale maps share a single mip chain. Read linear bytes in Dunes.
 name='T_RC2_CampPaving'
 task=setp(u.AssetImportTask(),automated=True,filename=str(root/(name+'.png')),destination_path=dest,destination_name=name,replace_existing=True,save=False)
 tools.import_asset_tasks([task])
 assert task.imported_object_paths
 tile=L.load_asset(dest+'/'+name)
 setp(tile,filter=u.TextureFilter.TF_BILINEAR,srgb=False,
      compression_settings=enum(u.TextureCompressionSettings,'TC_VectorDisplacementmap'),
      mip_gen_settings=enum(u.TextureMipGenSettings,'TMGS_SimpleAverage'),
      address_x=u.TextureAddress.TA_WRAP,address_y=u.TextureAddress.TA_WRAP)
 save(tile)
 log('tile surface',tile.get_name(),tile.blueprint_get_size_x(),tile.blueprint_get_size_y(),enum(u.MaterialSamplerType,'SAMPLERTYPE_LinearColor'))
 return tile
def paving_normals():
 for name in ('T_RC2_CampPaving_N','T_RC2_CampSand_N'):
  task=setp(u.AssetImportTask(),automated=True,filename=str(root/(name+'.png')),destination_path=dest,destination_name=name,replace_existing=True,save=False)
  tools.import_asset_tasks([task])
  assert task.imported_object_paths,name
  tile=L.load_asset(dest+'/'+name)
  setp(tile,compression_settings=enum(u.TextureCompressionSettings,'TC_Normalmap'),
       srgb=False,flip_green_channel=False,filter=u.TextureFilter.TF_BILINEAR,
       mip_gen_settings=enum(u.TextureMipGenSettings,'TMGS_SimpleAverage'),
       address_x=u.TextureAddress.TA_WRAP,address_y=u.TextureAddress.TA_WRAP)
  save(tile)
  log('normal',name,tile.blueprint_get_size_x(),tile.blueprint_get_size_y(),tile.get_editor_property('compression_settings'))
def west_pixels():
 return painted_atlas('WestRuins')
def painted_atlas(tag):
 # One nearest-sampled sheet for all painted surfaces and cutouts in the kit.
 name='T_RC2_'+tag
 task=setp(u.AssetImportTask(),automated=True,filename=str(root/(name+'.png')),destination_path=dest,destination_name=name,replace_existing=True,save=False)
 tools.import_asset_tasks([task])
 assert task.imported_object_paths
 tile=L.load_asset(dest+'/'+name)
 setp(tile,filter=u.TextureFilter.TF_NEAREST,compression_settings=enum(u.TextureCompressionSettings,'TC_EditorIcon'),
      srgb=True,mip_gen_settings=enum(u.TextureMipGenSettings,'TMGS_NoMipmaps'),
      address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
 assert (tile.blueprint_get_size_x(),tile.blueprint_get_size_y())==((1024,1024) if tag in ('CampLife','Town') else (512,512))
 save(tile)
 name='M_RC2_'+tag
 path=dest+'/'+name
 m=L.load_asset(path) if L.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
 M.delete_all_material_expressions(m)
 setp(m,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True,used_with_instanced_static_meshes=True,blend_mode=u.BlendMode.BLEND_MASKED)
 art=setp(M.create_material_expression(m,u.MaterialExpressionTextureSample,-460,0),texture=tile,sampler_type=enum(u.MaterialSamplerType,'SAMPLERTYPE_Color'))
 assert M.connect_material_property(art,'A',u.MaterialProperty.MP_OPACITY_MASK)
 assert M.connect_material_property(art,'RGB',u.MaterialProperty.MP_EMISSIVE_COLOR)
 M.recompile_material(m)
 save(m)
 log('painted atlas',tile.get_editor_property('filter'),m.get_path_name())
 return m
def court_maps(sheet='Court',size=1024):
 for suffix in ('','_N','_E'):
  name='T_RC2_'+sheet+suffix
  task=setp(u.AssetImportTask(),automated=True,filename=str(root/(name+'.png')),destination_path=dest,destination_name=name,replace_existing=True,save=False)
  tools.import_asset_tasks([task])
  assert task.imported_object_paths,name
  tile=L.load_asset(dest+'/'+name)
  assert tile.blueprint_get_size_x()==tile.blueprint_get_size_y()==size
  mode={'':'TC_EditorIcon','_N':'TC_Normalmap','_E':'TC_VectorDisplacementmap'}[suffix]
  setp(tile,filter=u.TextureFilter.TF_NEAREST,compression_settings=enum(u.TextureCompressionSettings,mode),
       srgb=suffix=='',flip_green_channel=False,mip_gen_settings=enum(u.TextureMipGenSettings,'TMGS_NoMipmaps'),
       address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
  save(tile)
  log('painted surface',name)
def dwelling_relief():
 # XY normal and B window mask use a single linear texture, shared by the shells and rear walls.
 name='T_RC2_DwellingRelief'
 task=setp(u.AssetImportTask(),automated=True,filename=str(root/(name+'.png')),destination_path=dest,destination_name=name,replace_existing=True,save=False)
 tools.import_asset_tasks([task])
 assert task.imported_object_paths
 tex=L.load_asset(dest+'/'+name)
 setp(tex,filter=u.TextureFilter.TF_NEAREST,srgb=False,compression_settings=enum(u.TextureCompressionSettings,'TC_VectorDisplacementmap'),
      mip_gen_settings=enum(u.TextureMipGenSettings,'TMGS_NoMipmaps'),address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
 save(tex)
 return tex
def prologue_glass(node):
 # MI_FrostedGlassLit uses a linear tint on an independent pane mask.
 # The town tiles in PrologueMap add their own RGB emissive artwork.
 return node('VectorParameter',-1050,1080,parameter_name='EmissiveColor',
             default_value=u.LinearColor(1.,.372553,0.,1.))
def dwelling_material(refresh=True,fitted=False):
 # The legacy material remains available for the original 1024 sheet.
 tex=L.load_asset(dest+'/T_RC2_Trades_N') if fitted else dwelling_relief() if refresh else L.load_asset(dest+'/T_RC2_DwellingRelief')
 name='M_RC2_TradesHomes' if fitted else 'M_RC2_Dwellings'
 m=L.load_asset(dest+'/'+name) if L.does_asset_exist(dest+'/'+name) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
 M.delete_all_material_expressions(m)
 setp(m,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,blend_mode=u.BlendMode.BLEND_MASKED,two_sided=True,tangent_space_normal=True)
 def node(n,x,y,**kw):return setp(M.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y),**kw)
 def write(a,p,k):assert M.connect_material_property(a,p,getattr(u.MaterialProperty,'MP_'+k)),k
 if fitted:setp(m,used_with_static_lighting=True)
 col=node('TextureSample',-950,-255,texture=L.load_asset(dest+('/T_RC2_Trades' if fitted else '/T_RC2_Town')),sampler_type=enum(u.MaterialSamplerType,'SAMPLERTYPE_Color'))
 mix=node('TextureSample',-950,128,texture=tex,sampler_type=enum(u.MaterialSamplerType,'SAMPLERTYPE_Normal' if fitted else 'SAMPLERTYPE_LinearColor'))
 if fitted:
  pane=node('TextureSample',-940,700,texture=L.load_asset(dest+'/T_RC2_Trades_E'),sampler_type=enum(u.MaterialSamplerType,'SAMPLERTYPE_LinearColor'))
 strength=node('ScalarParameter',-920,477,parameter_name='PaneStrength',default_value=3.5)
 c=node('Custom',-510,80,description='Sun, amber windows and corrugated metal',code="""Base=Pigment*.63;
 Glow=Pigment*float3(.69,.69,.76)+Pane*(Pigment*Gain*float3(1.,.67,.36)+Frost.rgb);
 return normalize(float3(Packed.xy*.89,Packed.z));""" if fitted else """float2 xy=(Packed.xy*2.-1.)*.89;
 Base=Pigment*.63;
 // Only the front elevations (top quarter of Town) get the extra frosted glass.
 float3 tint=Frost.rgb*(1.-step(.25,UV.y));
 Glow=Pigment*float3(.69,.69,.76)+Packed.b*(Pigment*Gain*float3(1.,.67,.36)+tint);
 return float3(xy,sqrt(saturate(1.-dot(xy,xy))));""",
  inputs=[setp(u.CustomInput(),input_name=k) for k in ('Pigment','Packed','Gain','Frost','Pane' if fitted else 'UV')],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
  additional_outputs=[setp(u.CustomOutput(),output_name=k,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3) for k in ('Base','Glow')])
 for a,p,k in [(col,'RGB','Pigment'),(mix,'RGB','Packed'),(strength,'','Gain'),(prologue_glass(node),'','Frost'),(pane,'R','Pane') if fitted else (node('TextureCoordinate',-930,660),'','UV')]:
  assert M.connect_material_expressions(a,p,c,k) or M.connect_material_expressions(a,'',c,k)
 write(c,'','NORMAL');write(c,'Base','BASE_COLOR');write(c,'Glow','EMISSIVE_COLOR');write(col,'A','OPACITY_MASK')
 write(node('Constant',-320,-280,r=.87),'','ROUGHNESS');write(node('Constant',-320,-390,r=.09),'','SPECULAR')
 M.recompile_material(m);save(m)
 if not refresh:return
 if not fitted and (root/'TradesUV.json').is_file():return
 for part in json.loads((root/'TownGeometry.json').read_text()):
  if part.startswith('House'):
   obj=L.load_asset(dest+'/SM_RC2_'+part)
   assert obj
   obj.set_material(0,m)
   save(obj)
   log('applied glass to',part)
def court_material(tower=False,sheet='Court'):
 name='M_RC2_'+sheet+('Tower' if tower else '')
 path=dest+'/'+name
 m=L.load_asset(path) if L.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
 M.delete_all_material_expressions(m)
 setp(m,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,blend_mode=u.BlendMode.BLEND_MASKED,two_sided=True,tangent_space_normal=True)
 # Compile the surface lightmap permutation before parallel map loading.
 # Otherwise a previously baked cart can fall back to grey on first draw.
 if sheet in ('Cargo','Trades'):setp(m,used_with_static_lighting=True)
 def node(n,x,y,**props):return setp(M.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y),**props)
 def plug(a,p,b,k):
  assert M.connect_material_expressions(a,p,b,k) or M.connect_material_expressions(a,'',b,k),k
 def write(a,p,k):assert M.connect_material_property(a,p,getattr(u.MaterialProperty,'MP_'+k)),k
 def sample(suffix,mode,y):
  return node('TextureSample',-1050,y,texture=L.load_asset(dest+'/T_RC2_'+sheet+suffix),sampler_type=enum(u.MaterialSamplerType,'SAMPLERTYPE_'+mode))
 col=sample('','Color',-400)
 pins=[('Art',col,'RGB'),('Opacity',col,'A'),('Relief',sample('_N','Normal',-115),'RGB'),('Mask',sample('_E','LinearColor',175),'R'),
       ('RG',node('TextureCoordinate',-1050,470,coordinate_index=1),''),
       ('BlueGlow',node('TextureCoordinate',-1050,610,coordinate_index=2),''),
       ('PaneStrength',node('ScalarParameter',-1050,760,parameter_name='PaneStrength',default_value=2.82),''),
       ('DepthScale',node('ScalarParameter',-1050,925,parameter_name='DepthScale',default_value=.85),'')]
 # Keep the gate lanterns and other masked props on their own palette.
 pins.append(('Frost',prologue_glass(node) if sheet in ('Court','Trades') else node('Constant3Vector',-1050,1080,constant=u.LinearColor(0,0,0,1)), ''))
 c=node('Custom',-580,-100,description='Painted masonry, relief and illuminated glass',code=(root/'Court.ush').read_text(),inputs=[setp(u.CustomInput(),input_name=k) for k,a,p in pins],
   output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,additional_outputs=[setp(u.CustomOutput(),output_name=k,output_type=u.CustomMaterialOutputType.CMOT_FLOAT1 if k=='Alpha' else u.CustomMaterialOutputType.CMOT_FLOAT3) for k in ('Base','Glow','Alpha')])
 for k,a,p in pins:plug(a,p,c,k)
 write(c,'','NORMAL');write(c,'Base','BASE_COLOR');write(c,'Glow','EMISSIVE_COLOR')
 write(node('Constant',-230,-330,r=.88),'','ROUGHNESS');write(node('Constant',-230,-450,r=.08),'','SPECULAR')
 if tower or sheet=='SouthGate':
  cut=node('Custom',-540,575,description='Camera cutaway',code=(root/('Staging.ush' if tower else 'SouthGate.ush')).read_text(),inputs=[setp(u.CustomInput(),input_name=k) for k in ('Location','Origin','Eye')],output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
  for j,(k,kind) in enumerate([('Location','WorldPosition'),('Origin','ActorPositionWS'),('Eye','CameraPositionWS')]):plug(node(kind,-805,480+130*j),'',cut,k)
  mask=node('Multiply',-204,360);plug(c,'Alpha',mask,'A');plug(cut,'',mask,'B');write(mask,'','OPACITY_MASK')
 else:write(c,'Alpha','OPACITY_MASK')
 M.recompile_material(m);save(m);log('painted building',name)
def trade_materials():
 court_maps('Trades',2048)
 court_material(sheet='Trades')
 court_material(True,'Trades')
 dwelling_material(refresh=False,fitted=True)
def trade_build():
 # Import the eleven exterior meshes only. Leave interiors, lanterns and maps untouched.
 trade_materials()
 homes=[k for k in json.loads((root/'TownGeometry.json').read_text()) if k.startswith('House')]
 assert len(homes)==8
 import_kit('TownGeometry.json',True,homes)
 import_kit('CourtGeometry.json',True,['GreatTower','GreatPortal','PriestHouse'])
def court_build():
 trade_materials()
 court_maps()
 court_material();court_material(True)
 material('Dunes')
 import_kit('CourtGeometry.json',True)
 dwelling_material()

def material(tag):
 name='M_RC2_'+tag;path=dest+'/'+name
 m=L.load_asset(path) if L.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
 M.delete_all_material_expressions(m)
 def node(n,x,y,**props):return setp(M.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y),**props)
 inputs=[]
 def add(k,n,p='',**kw):
  a=node(n,-940,len(inputs)*195,**kw)
  inputs.append((k,a,p))
 if tag in ['Interior','Dunes','Greenbank','Staging','Laundry']:
  setp(m,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True,used_with_instanced_static_meshes=True)
  add('Location','WorldPosition')
  add('Clock','Time')
  if tag=='Dunes':
   setp(m,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,tangent_space_normal=False)
   add('StripUV','TextureCoordinate',coordinate_index=0)
   add('Layers','VertexColor')
   inputs.append(('EdgeAlpha',inputs[-1][1],'A'))
   def surface(pin,path,mode):
    tex=L.load_asset(path)
    assert tex,path
    add(pin,'TextureObject',texture=tex,sampler_type=enum(u.MaterialSamplerType,'SAMPLERTYPE_'+mode))
   surface('Court',dest+'/T_RC2_Court','Color')
   surface('CourtN',dest+'/T_RC2_Court_N','Normal')
   surface('Paving',dest+'/T_RC2_CampPaving','LinearColor')
   surface('StoneN',dest+'/T_RC2_CampPaving_N','Normal')
   surface('SandN',dest+'/T_RC2_CampSand_N','Normal')
   rocks='/Game/textures/HeremusMapTexture/'
   surface('RockFace',rocks+'T_MountainBase','Color')
   surface('RockFaceN',rocks+'Normals/T_MountainBaseNormal','Normal')
   surface('Lip',rocks+'T_CliffBevel_Rock','Color')
   surface('LipN',rocks+'Normals/T_CliffTop_Normal','Normal')
   surface('Scree',rocks+'T_Cliffbase','Color')
   surface('ScreeN',rocks+'T_CliffbaseNormal','Normal')
  else:
   add('RG','TextureCoordinate',coordinate_index=1)
   add('BlueGlow','TextureCoordinate',coordinate_index=2)
   add('Normal','PixelNormalWS')
 elif tag=='Canopy':
  setp(m,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True,used_with_instanced_static_meshes=True,blend_mode=u.BlendMode.BLEND_MASKED)
  add('Pixels','TextureSampleParameter2D',parameter_name='SpriteTexture',texture=L.load_asset(dest+'/T_RC2_GardenPear'))
  assert M.connect_material_property(inputs[-1][1],'A',u.MaterialProperty.MP_OPACITY_MASK)
  add('Tint','VertexColor')
  add('Location','WorldPosition')
 elif tag in ('Valley','Grove'):
  setp(m,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True)
  add('Location','WorldPosition')
  add('Valley','TextureObject',texture=L.load_asset(dest+'/T_RC2_'+tag))
 else:
  setp(m,material_domain=u.MaterialDomain.MD_POST_PROCESS,blendable_location=enum(u.BlendableLocation,'BL_AFTER_TONEMAPPING'))
  add('Scene','SceneTexture','Color',scene_texture_id=enum(u.SceneTextureId,'PPI_PostProcessInput0'))
  add('Stencil','SceneTexture','Color',scene_texture_id=enum(u.SceneTextureId,'PPI_CustomStencil'))
  add('Depth','SceneTexture','Color',scene_texture_id=enum(u.SceneTextureId,'PPI_SceneDepth'))
  add('RoomDepth','SceneTexture','Color',scene_texture_id=enum(u.SceneTextureId,'PPI_CustomDepth'))
  if tag!='AirloftPortrait':
   add('Street','TextureObjectParameter',parameter_name='Street',texture=L.load_asset(dest+'/T_RC2_GardenPear'))
   add('HasStreet','ScalarParameter',parameter_name='HasStreet',default_value=0.)
   add('Dusk','ScalarParameter',parameter_name='Dusk',default_value=0.)
 c=node('Custom',-440,10,description='Rediit Camp '+tag,code=(root/(('Interior' if tag in ('Staging','Laundry') else tag)+'.ush')).read_text(),inputs=[setp(u.CustomInput(),input_name=k) for k,a,p in inputs],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
 for k,a,p in inputs:assert M.connect_material_expressions(a,p,c,k) or M.connect_material_expressions(a,'',c,k),k
 if tag=='Dunes':
  # Return the world normal first, then reuse the same samples for both light terms.
  setp(c,additional_outputs=[setp(u.CustomOutput(),output_name=k,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3) for k in ('CampAlbedo','PaintedLight')])
  assert M.connect_material_property(c,'',u.MaterialProperty.MP_NORMAL)
  assert M.connect_material_property(c,'CampAlbedo',u.MaterialProperty.MP_BASE_COLOR)
  assert M.connect_material_property(c,'PaintedLight',u.MaterialProperty.MP_EMISSIVE_COLOR)
  assert M.connect_material_property(node('Constant',-220,600,r=.94),'',u.MaterialProperty.MP_ROUGHNESS)
  assert M.connect_material_property(node('Constant',-220,470,r=.04),'',u.MaterialProperty.MP_SPECULAR)
 else:
  assert M.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 if tag=='Laundry':
  # Original authored cloth reaches from the sloping line to the free hem.
  pos=node('TransformPosition',-735,906,transform_source_type=enum(u.MaterialPositionTransformSource,'TRANSFORMPOSSOURCE_World'),transform_type=enum(u.MaterialPositionTransformSource,'TRANSFORMPOSSOURCE_Local'))
  assert M.connect_material_expressions(inputs[0][1],'',pos,'Input') or M.connect_material_expressions(inputs[0][1],'',pos,'')
  wind=node('Custom',-400,868,description='Pinned cloth',code=(root/'Laundry.ush').read_text(),inputs=[setp(u.CustomInput(),input_name=k) for k in ('LocalPos','Clock','Location')],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
  for k,n in [('LocalPos',pos),('Clock',inputs[1][1]),('Location',inputs[0][1])]:
   assert M.connect_material_expressions(n,'',wind,k)
  # MP_WorldPositionOffset is hidden in UE 4.27's Python enum.
  u.SystemLibrary.execute_console_command(u.EditorLevelLibrary.get_editor_world(),'Camp.Town cloth')
 if tag=='Staging':
  setp(m,blend_mode=u.BlendMode.BLEND_MASKED)
  eye=node('CameraPositionWS',-940,1230)
  origin=node('ActorPositionWS',-940,1370)
  cut=node('Custom',-440,1100,description='Expose stair run',code=(root/'Staging.ush').read_text(),inputs=[setp(u.CustomInput(),input_name=k) for k in ('Location','Origin','Eye')],output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
  for k,a in [('Eye',eye),('Origin',origin),('Location',inputs[0][1])]:assert M.connect_material_expressions(a,'',cut,k)
  assert M.connect_material_property(cut,'',u.MaterialProperty.MP_OPACITY_MASK)
 M.recompile_material(m);save(m);log('material',m.get_name())
 return m
lantern_parts=set(["SunPavilion","SunRoom","IndigoShelter","MineRoom","Shade","Sign","Stall0","Stall1","Stall2","IndigoShelterOchre","SunPavilionPine","PriestHouse","BellWatch","GreatTower","GreatScaffold"])
def lantern_materials():
 # Keep the art on the building so cutaways hide the lanterns and canvas together.
 tile=dest+'/T_RC2_Lantern'
 task=setp(u.AssetImportTask(),automated=True,filename=str(root/'T_RC2_Lantern.png'),destination_path=dest,destination_name='T_RC2_Lantern',replace_existing=True,save=False)
 tools.import_asset_tasks([task])
 assert task.imported_object_paths
 tex=L.load_asset(tile)
 assert tex.blueprint_get_size_x()==tex.blueprint_get_size_y()==32
 setp(tex,filter=u.TextureFilter.TF_NEAREST,compression_settings=enum(u.TextureCompressionSettings,'TC_EditorIcon'),srgb=True,
      mip_gen_settings=enum(u.TextureMipGenSettings,'TMGS_NoMipmaps'),address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
 save(tex)
 for stairs in [False,True]:
  name='M_RC2_Lantern'+('Stairs' if stairs else '')
  path=dest+'/'+name
  m=L.load_asset(path) if L.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
  M.delete_all_material_expressions(m)
  setp(m,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED)
  def node(n,x,y,**props):return setp(M.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y),**props)
  art=node('TextureSample',-850,-240,texture=tex,sampler_type=enum(u.MaterialSamplerType,'SAMPLERTYPE_Color'))
  glow=node('Multiply',-350,-180,const_b=1.9)
  assert M.connect_material_expressions(art,'RGB',glow,'A')
  assert M.connect_material_property(glow,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
  if stairs:
   mask=node('Multiply',-290,70)
   cut=node('Custom',-590,203,description='Match scaffold cutaway',code=(root/'Staging.ush').read_text(),inputs=[setp(u.CustomInput(),input_name=k) for k in ('Location','Origin','Eye')],output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
   for j,(k,kind) in enumerate([('Eye','CameraPositionWS'),('Origin','ActorPositionWS'),('Location','WorldPosition')]):
    assert M.connect_material_expressions(node(kind,-970,140+j*140),'',cut,k)
   assert M.connect_material_expressions(art,'A',mask,'A')
   assert M.connect_material_expressions(cut,'',mask,'B')
   assert M.connect_material_property(mask,'',u.MaterialProperty.MP_OPACITY_MASK)
  else:
   assert M.connect_material_property(art,'A',u.MaterialProperty.MP_OPACITY_MASK)
  M.recompile_material(m)
  save(m)
 log('Lantern sprite',tex.get_editor_property('filter'))
def build(reimport=False):
 L.make_directory(dest)
 if not L.does_asset_exist(dest+'/T_RC2_Valley'):
  t=setp(u.AssetImportTask(),automated=True,filename=str(root/'T_RC2_Valley.png'),destination_path=dest,save=True)
  tools.import_asset_tasks([t])
  assert t.imported_object_paths
 if not L.does_asset_exist(dest+'/T_RC2_Grove'):
  t=setp(u.AssetImportTask(),automated=True,filename=str(root/'T_RC2_Grove.png'),destination_path=dest,save=True)
  tools.import_asset_tasks([t])
  assert t.imported_object_paths
 material('Grove')
 sky=material('Valley')
 paint=material('Interior')
 material('Staging')
 paving_texture()
 paving_normals()
 court_maps();court_material();court_material(True)
 trade_materials()
 material('Dunes')
 shade=material('Surround')
 lantern_materials()
 if (root/'SouthGateGeometry.json').exists():
  court_maps('SouthGate',512)
  court_material(sheet='SouthGate')
  import_kit('SouthGateGeometry.json',reimport)
 if (root/'CargoGeometry.json').exists():
  court_maps('Cargo',512)
  court_material(sheet='Cargo')
  import_kit('CargoGeometry.json',reimport)
 import_kit('Geometry.json',reimport)
 if (root/'LifeGeometry.json').exists():
  painted_atlas('CampLife')
  import_kit('LifeGeometry.json',reimport)
 if (root/'TownGeometry.json').exists():
  material('Laundry')
  painted_atlas('Town')
  import_kit('TownGeometry.json',reimport)
 if (root/'NorthGeometry.json').exists():import_kit('NorthGeometry.json',reimport)
 if (root/'GreatTowerGeometry.json').exists():import_kit('GreatTowerGeometry.json',reimport)
 if (root/'RuinGeometry.json').exists():
  west_pixels()
  import_kit('RuinGeometry.json',reimport)
 if (root/'WaterGeometry.json').exists():
  painted_atlas('WaterHouse')
  import_kit('WaterGeometry.json',reimport)
 if (root/'BankGeometry.json').exists():
  import runpy
  material('Greenbank')
  import_kit('BankGeometry.json',reimport)
  runpy.run_path(str(root/'WindAssets.py'))['wind_assets']()
  material('Canopy')
 import_kit('CourtGeometry.json',reimport)
 dwelling_material()
def import_kit(manifest,reimport=False,only=None):
 sky=L.load_asset(dest+'/M_RC2_Valley')
 paint=L.load_asset(dest+'/M_RC2_Interior')
 for part,(n,hulls) in json.loads((root/manifest).read_text()).items():
  if manifest=='Geometry.json' and part in ('OreCart','Stool','Stores') and (root/'CargoGeometry.json').exists():continue
  if only is not None and part not in only:continue
  if manifest in ('NorthGeometry.json','GreatTowerGeometry.json') and part in json.loads((root/'CourtGeometry.json').read_text()): continue
  name='SM_RC2_'+part;path=dest+'/'+name
  if reimport or not L.does_asset_exist(path):
   opt=setp(u.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_as_skeletal=False,import_textures=False,import_materials=False)
   setp(opt.get_editor_property('static_mesh_import_data'),combine_meshes=True,convert_scene_unit=True,auto_generate_collision=False,one_convex_hull_per_ucx=True,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
   task=setp(u.AssetImportTask(),options=opt,automated=True,replace_existing=reimport,filename=str(root/(name+'.fbx')),destination_path=dest,destination_name=name,save=False)
   tools.import_asset_tasks([task])
   assert len(task.imported_object_paths)==1,task.imported_object_paths
  mesh=L.load_asset(path)
  if manifest=='TownGeometry.json' and part.startswith('House'):
   facade=L.load_asset(dest+'/M_RC2_TradesHomes')
   assert facade
   mesh.set_material(0,facade)
  else:mesh.set_material(0,L.load_asset(dest+'/M_RC2_Town') if manifest=='TownGeometry.json' else L.load_asset(dest+'/M_RC2_CampLife') if manifest=='LifeGeometry.json' else L.load_asset(dest+'/M_RC2_WaterHouse') if part in ('WaterHouse','CisternLine') else L.load_asset(dest+'/M_RC2_WestRuins') if part in ('WidowRuin','DroneRuin') else L.load_asset(dest+'/M_RC2_Staging') if part in ('GreatScaffold','GreatTower') else sky if part=='Valley' else L.load_asset(dest+'/M_RC2_Greenbank') if part=='Greenbank' else paint)
  if manifest in ('CourtGeometry.json','SouthGateGeometry.json','CargoGeometry.json'):
   sheet='Cargo' if manifest=='CargoGeometry.json' else 'SouthGate' if manifest=='SouthGateGeometry.json' else 'CourtTower' if part=='GreatTower' else 'Court'
   if part in ('GreatTower','GreatPortal','PriestHouse'):sheet='TradesTower' if part=='GreatTower' else 'Trades'
   painted=L.load_asset(dest+'/M_RC2_'+sheet)
   assert painted
   for j in range(len(mesh.get_editor_property('static_materials'))):mesh.set_material(j,painted)
  if part in lantern_parts:
   slots=mesh.get_editor_property('static_materials')
   names=[str(slot.get_editor_property('material_slot_name')) for slot in slots]
   log('Lantern slots',part,names)
   indices=[j for j,n in enumerate(names) if 'lantern' in n.lower()]
   assert len(indices)==1 and len(slots)>=2,(part,names)
   lamp=L.load_asset(dest+'/M_RC2_Lantern'+('Stairs' if part in ('GreatTower','GreatScaffold') else ''))
   assert lamp
   base=mesh.get_material(0)
   for j in range(len(names)):mesh.set_material(j,lamp if j==indices[0] else base)
  data=S.get_lod_build_settings(mesh,0)
  setp(data,use_full_precision_u_vs=True,generate_lightmap_u_vs=False,distance_field_resolution_scale=0.)
  S.set_lod_build_settings(mesh,0,data)
  save(mesh)
  count=S.get_convex_collision_count(mesh)
  log(part,count,S.get_number_verts(mesh,0),mesh.get_bounding_box())
  assert count==hulls or (hulls==0 and count<1),(count,hulls)
if __name__=='__main__':build()
