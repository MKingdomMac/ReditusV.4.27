"""Run in Blender background mode. AO and canopy shade baked into UV1."""
import bpy,runpy,json
from pathlib import Path
out=Path(__file__).resolve().parent
plan=runpy.run_path(str(out/'BankLayout.py'))
trees,bushes=plan['design']()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
name='SM_RC2_Greenbank'
mesh=bpy.data.meshes.new(name)
points=[];faces=[];lighting=[]
plants=[(x,n,h) for x,n,k,h,*_ in trees]+[(x,n,s*130) for x,n,k,s in bushes]
width=301
for j in range(71):
    n=2400+j*60
    relevant=[(x,y,h) for x,y,h in plants if abs(y-n)<.58*h]
    for i in range(width):
        x=(i-width//2)*60
        z=plan['height'](x,n)
        shadow=contact=0.
        for px,py,h in relevant:
            if abs(px-x)>h:continue
            u,v=(x-px)/h,(n-py)/h
            shadow=max(shadow,1.-((u+.14)/.54)**2-((v-.03)/.34)**2)
            contact=max(contact,1.-(u/.19)**2-(v/.14)**2)
        points.append((x*.01,n*.01,z*.01))
        lighting.append((shadow,contact))
        k=j*width+i
        if j*i:faces.append((k-width-1,k-width,k,k-1))
# Roll the two outlying ends into the lower sand instead of exposing the
# cut edge of the bank. The middle of the skirt remains under the tile map.
# No collision or new components. Preserve the original turf and shadow UVs.
from math import sin, cos
prev=0
for row in range(1,11):
    start=len(points)
    t=row/10.
    for i in range(width):
        x=(i-width//2)*60
        rim=plan['smooth']((abs(x+500.)-4420.)/480.)
        fan=.70*sin(x/241.)+.30*cos(x/105.)
        ridge=sin(x/161.+1.4*t)+.44*sin(x/79.-2.*t)
        reach=540.+rim*(282.+164.*fan)
        depth=421.*t + t*(1.-t)*rim*(123.*ridge-100.*fan)
        z=2.-depth
        n=2400.-reach*t
        points.append((x*.01,n*.01,z*.01))
        lighting.append((.35*t+.16*t*(1.-t)*ridge,.12*t))
        if i:faces.append((start+i-1,start+i,prev+i,prev+i-1))
    prev=start
mesh.from_pydata(points,[],faces)
mesh.update()
assert not mesh.validate()
mesh.uv_layers.new(name='Surface')
mesh.uv_layers.new(name='Shadows')
mesh.uv_layers.new(name='Base')
a,b,c=mesh.uv_layers
for corner in mesh.loops:
    k=corner.vertex_index
    a.data[corner.index].uv=points[k][:2]
    b.data[corner.index].uv=lighting[k]
    c.data[corner.index].uv=(0.,0.)
for face in mesh.polygons:face.use_smooth=True
obj=bpy.data.objects.new(name,mesh)
bpy.context.scene.collection.objects.link(obj)
bpy.context.view_layer.objects.active=obj
obj.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',mesh_smooth_type='FACE',use_triangles=True,add_leaf_bones=False,colors_type='NONE')
(out/'BankGeometry.json').write_text(json.dumps({'Greenbank':[len(faces),0]}))
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Greenbank.blend'))
