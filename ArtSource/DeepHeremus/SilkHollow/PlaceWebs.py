"""Silk Hollow web art and non-destructive trap placement for Unreal 4.27."""
from pathlib import Path
import json, runpy, unreal as u
here=Path(__file__).resolve().parent
T=runpy.run_path(str(here/'ImportStrata.py'))
cfg,take,save,tools,dest=[T[k] for k in ('cfg','take','save','tools','dest')]
E,L,V=u.EditorLevelLibrary,u.EditorAssetLibrary,u.Vector
# Positions are in the editable grid. Webs and patrols are independent.
detours=runpy.run_path(str(here/'Brood.py'))['DETOURS']
sites=[
    ('West',-8,6,'Veil'),('East',9,13,'Torn'),('Basin',-10,15,'Orb'),
    ('Hatchery',-5,36,'Orb'),('Spillway',5,36,'Torn'),
    ('Funnel',6,41,'Veil'),('Gallery',2,46,'Orb'),
    ('Burrow',-3,57,'Veil'),('Veil',9,64,'Orb'),('Guard',-1,69,'Torn')
]+[(tag,x,y,art) for tag,(x,y,art,yaw,width) in detours.items()]

def fit_web(trap,tag):
    if tag in detours:
        yaw,width=detours[tag][3:]
        trap.set_actor_rotation(u.Rotator(0,0,yaw),True)
        trap.set_actor_scale3d(V(width,1.25,1.27))

def silk_material():
    M=u.MaterialEditingLibrary
    name='M_DH_WebSilk'
    path=dest+'/'+name
    if L.does_asset_exist(path):
        mat=L.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    cfg(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT,
        two_sided=True,disable_depth_test=False)
    def node(kind,x,y,**kw):
        return cfg(M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**kw)
    def param(name,y,value,**kw):
        return node('ScalarParameter',-920,y,parameter_name=name,group='Silk',default_value=value,**kw)
    def inputs(pins):
        return [cfg(u.CustomInput(),input_name=k) for k in pins]
    pull=node('TextureCoordinate',-920,340,coordinate_index=2)
    pins=dict(Strand=node('TextureCoordinate',-920,-710,coordinate_index=0),
              Fiber=node('TextureCoordinate',-920,-570,coordinate_index=1),
              Eye=node('CameraVectorWS',-920,-410),Thickness=param('Thickness',-255,1.),
              RestOpacity=param('Rest Opacity',-60,.36),Sheen=param('Sheen',140,.72),Pull=pull)
    shade=node('Custom',-405,-350,description='Silk filament and dew',inputs=inputs(pins),
               output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
               additional_outputs=[cfg(u.CustomOutput(),output_name='SilkAlpha',output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)],
               code=(here/'WebSilk.hlsl').read_text())
    for k,v in pins.items():assert M.connect_material_expressions(v,'',shade,k),k
    assert M.connect_material_property(shade,'return',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert M.connect_material_property(shade,'SilkAlpha',u.MaterialProperty.MP_OPACITY)
    M.recompile_material(mat)
    save(mat)
    return mat

def silk_instances(master):
    """Create missing styles once. Leave the artist's parameter overrides intact."""
    M=u.MaterialEditingLibrary
    styles={}
    for art in ('Orb','Veil','Torn'):
        name='MI_DH_WebSilk_'+art
        path=dest+'/'+name
        if L.does_asset_exist(path):
            child=L.load_asset(path)
        else:
            child=tools.create_asset(name,dest,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
            M.set_material_instance_parent(child,master)
            M.update_material_instance(child)
            save(child)
        assert isinstance(child,u.MaterialInstanceConstant) and child.get_editor_property('parent')==master,path
        styles[getattr(u.SilkWeave,art.upper())]=child
    return styles

def bind_silk(trap,styles):
    # Keep custom materials and hand-placed anchors when upgrading existing traps.
    m=styles[trap.get_editor_property('weave')]
    current=trap.get_editor_property('silk_material')
    if current and current!=m.get_editor_property('parent'):return
    trap.modify()
    trap.set_editor_property('silk_material',m)
    trap.spin_web()
    web=trap.get_component_by_class(u.ProceduralMeshComponent)
    assert web.get_num_sections()==1 and web.get_material(0)==m,trap.get_actor_label()
    u.log('SILK weave '+str((trap.get_actor_label(),m.get_name())))

def dress(trap,tag,art,styles):
    # Tie each upper stay into the closest rock face on that side. Store local
    # coordinates so the anchors remain editable with the viewport widgets.
    p=trap.get_actor_location()
    transform=trap.get_actor_transform()
    edges=json.loads((here/'Layout.json').read_text())['edges']
    def anchor(sign):
        choices=[]
        for i,j,z,kind,q in edges:
            dx,dy=i*240-p.x,-j*240-p.y
            if dx*sign<185 or kind in ('Lip','Drop'):continue
            h=min(p.z+185,z+(105 if kind=='Outcrop' else 167))
            choices.append((dx*dx+dy*dy+max(0,p.z+155-h)**2,dx,dy,h))
        _,dx,dy,h=min(choices)
        t=1.-64./max(abs(dx),abs(dy))
        return transform.inverse_transform_location(V(p.x+t*dx,p.y+t*dy,h))
    trap.modify()
    cfg(trap,weave=getattr(u.SilkWeave,art.upper()),weave_seed=37+sum(ord(c) for c in tag),
        left_tie=anchor(-1),right_tie=anchor(1))
    bind_silk(trap,styles)

def import_silk():
    silk_instances(silk_material())
    shell=take('SM_DH_Silk_Weir','.fbx')
    shell.set_material(0,L.load_asset('/Game/Art/DeepHeremus/StatueTown/M_DH_StatueSquare'))
    save(shell)
    u.log("SILLS shell "+shell.get_name())

def place():
    assert E.get_editor_world().get_name()=='SilkHollow'
    actors=E.get_all_level_actors()
    names={a.get_actor_label():a for a in actors}
    floor=names['SH | Silk_Floor']
    for a in (floor,names['SH | Silk_Walls']):
        if a.get_editor_property('chunk_size')!=10:a.set_editor_property('chunk_size',10)
        assert sum(c.get_instance_count() for c in a.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent))==len(a.get_editor_property('occupied_blocks'))
    table=L.load_asset('/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Buffs')
    assert table and 'Slow' in map(str,u.DataTableFunctionLibrary.get_data_table_row_names(table))
    spider=[a for a in actors if a.actor_has_tag('SilkSpider')]
    styles=silk_instances(L.load_asset(dest+'/M_DH_WebSilk'))
    for tag,x,y,art in sites:
        label='SH | Web '+tag
        if label in names:
            bind_silk(names[label],styles)
            continue
        X,Y=x*240,-y*240
        h=u.SystemLibrary.line_trace_single(E.get_editor_world(),V(X,Y,155),V(X,Y,-166),u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,spider,u.DrawDebugTrace.NONE,True)
        assert h and h.to_tuple()[9]==floor,(tag,h)
        pos=V(X,Y,h.to_tuple()[5].z-.6)
        if hasattr(u,'SilkBuilder'):trap=u.SilkBuilder.place(E.get_editor_world(),u.ReditusWebTrap,pos,u.Rotator())
        else:trap=E.spawn_actor_from_class(u.ReditusWebTrap,pos)
        trap.set_actor_label(label)
        trap.set_folder_path('Silk Hollow/Webs')
        fit_web(trap,tag)
        cfg(trap,status_table=table)
        dress(trap,tag,art,styles)
    placed={a.get_actor_label() for a in E.get_all_level_actors() if isinstance(a,u.ReditusWebTrap)}
    missing={'SH | Web '+tag for tag,x,y,art in sites}-placed
    assert not missing,('Missing web sites',missing)
def install():
    import_silk()
    assert E.load_level('/Game/maps/SilkHollow')
    place()
    assert E.save_current_level()
    u.log('SILLS webs saved')
