"""A single masked plane, in the same coordinate system as a 192px Paper2D frame."""
import bpy
from pathlib import Path
root=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
key='SM_RC2_Crown'
m=bpy.data.meshes.new(key)
m.from_pydata([(-.96,0,0),(.96,0,0),(.96,0,1.92),(-.96,0,1.92)],[],[(0,1,2,3)])
m.update()
layer=m.uv_layers.new(name='First frame')
for i,uv in enumerate(((0,.75),(.25,.75),(.25,1),(0,1))):
    layer.data[i].uv=uv
obj=bpy.data.objects.new(key,m)
bpy.context.scene.collection.objects.link(obj)
bpy.context.view_layer.objects.active=obj
obj.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(root/(key+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False,colors_type='NONE')

