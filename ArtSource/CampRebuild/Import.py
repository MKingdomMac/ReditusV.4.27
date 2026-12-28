"""Build materials and import the camp models in a staging project."""
from pathlib import Path
import unreal as u,json
root=Path(__file__).resolve().parent
dest='/Game/CampRebuild/Art'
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
def material(tag):
 name='M_RB_'+tag;path=dest+'/'+name
 m=L.load_asset(path) if L.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
 M.delete_all_material_expressions(m)
 def node(n,x,y,**props):return setp(M.create_material_expression(m,getattr(u,'MaterialExpression'+n),x,y),**props)
 inputs=[]
 def add(k,n,p='',**kw):
  a=node(n,-940,len(inputs)*195,**kw)
  inputs.append((k,a,p))
 if tag in ['Interior','Dunes']:
  setp(m,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True,used_with_instanced_static_meshes=True)
  add('RG','TextureCoordinate',coordinate_index=1)
  add('BlueGlow','TextureCoordinate',coordinate_index=2)
  add('Location','WorldPosition')
  add('Normal','PixelNormalWS')
  add('Clock','Time')
 else:
  setp(m,material_domain=u.MaterialDomain.MD_POST_PROCESS,blendable_location=enum(u.BlendableLocation,'BL_AFTER_TONEMAPPING'))
  add('Scene','SceneTexture','Color',scene_texture_id=enum(u.SceneTextureId,'PPI_PostProcessInput0'))
  add('Stencil','SceneTexture','Color',scene_texture_id=enum(u.SceneTextureId,'PPI_CustomStencil'))
  add('Depth','SceneTexture','Color',scene_texture_id=enum(u.SceneTextureId,'PPI_SceneDepth'))
  add('RoomDepth','SceneTexture','Color',scene_texture_id=enum(u.SceneTextureId,'PPI_CustomDepth'))
  add('Dusk','ScalarParameter',parameter_name='Dusk',default_value=0.)
 c=node('Custom',-440,10,description='Rediit Camp '+tag,code=(root/(tag+'.ush')).read_text(),inputs=[setp(u.CustomInput(),input_name=k) for k,a,p in inputs],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
 for k,a,p in inputs:assert M.connect_material_expressions(a,p,c,k) or M.connect_material_expressions(a,'',c,k),k
 assert M.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 M.recompile_material(m);save(m);log('material',m.get_name())
 return m
def build(reimport=False):
 L.make_directory(dest)
 paint=material('Interior')
 material('Dunes')
 shade=material('Surround')
 for part,(n,hulls) in json.loads((root/'Geometry.json').read_text()).items():
  name='SM_RB_'+part;path=dest+'/'+name
  if reimport or not L.does_asset_exist(path):
   opt=setp(u.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_as_skeletal=False,import_textures=False,import_materials=False)
   setp(opt.get_editor_property('static_mesh_import_data'),combine_meshes=True,convert_scene_unit=True,auto_generate_collision=False,one_convex_hull_per_ucx=True,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
   task=setp(u.AssetImportTask(),options=opt,automated=True,replace_existing=reimport,filename=str(root/(name+'.fbx')),destination_path=dest,destination_name=name,save=False)
   tools.import_asset_tasks([task])
   assert len(task.imported_object_paths)==1,task.imported_object_paths
  mesh=L.load_asset(path)
  mesh.set_material(0,paint)
  data=S.get_lod_build_settings(mesh,0)
  setp(data,use_full_precision_u_vs=True,generate_lightmap_u_vs=False,distance_field_resolution_scale=0.)
  S.set_lod_build_settings(mesh,0,data)
  save(mesh)
  count=S.get_convex_collision_count(mesh)
  log(part,count,S.get_number_verts(mesh,0),mesh.get_bounding_box())
  assert count==hulls or (hulls==0 and count<1),(count,hulls)
if __name__=='__main__':build()



