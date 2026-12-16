"""Background Blender 5 exporter. Local +Y faces the road, base at ground level."""
import bpy, math
from pathlib import Path

if not bpy.app.background:
    raise RuntimeError('Use Blender in background mode')
bpy.ops.wm.read_factory_settings(use_empty=True)
name = 'SM_DH_Sandfront'
verts, tex, faces = [], [], []
# Bow the front around the base of the updraft, with a crest leaning forward.
cols, rows = 24, 9
for j in range(rows+1):
    h = j / rows
    for i in range(cols+1):
        u = i / cols
        a = (u-.5)*2
        depth = 13*a*a + 1.1*math.sin(a*9+h*3) - 3.8*math.sin(h*7.2)
        verts.append((a*50, depth, 100*h))
        tex.append((u,h))
        v = j*(cols+1)+i
        if j and i:
            faces.append((v-cols-2, v-cols-1, v, v-1))
m = bpy.data.meshes.new(name)
m.from_pydata(verts, [], faces)
m.update()
ob = bpy.data.objects.new(name, m)
bpy.context.collection.objects.link(ob)
layer = m.uv_layers.new(name='Altitude')
for l in m.loops:
    layer.data[l.index].uv = tex[l.vertex_index]
bpy.context.view_layer.objects.active = ob
ob.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(Path(__file__).with_name(name+'.fbx')),
    use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z',
    apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS',
    mesh_smooth_type='FACE', use_tspace=True, use_triangles=True, add_leaf_bones=False)
