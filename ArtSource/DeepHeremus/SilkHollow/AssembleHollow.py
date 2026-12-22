"""UE 4.27. Run in a private copy. Only save Silk Hollow assets and Deep Heremus."""
import json, runpy, math
from pathlib import Path
import unreal as u
E,L,S,V=u.EditorLevelLibrary,u.EditorAssetLibrary,u.EditorStaticMeshLibrary,u.Vector
here=Path(__file__).resolve().parent
dest='/Game/Art/DeepHeremus/SilkHollow'
room='/Game/maps/SilkHollow'
surface='/Game/maps/DeepHeremus'
layout=json.loads((here/'Layout.json').read_text())
breach=json.loads((here/'Breach.json').read_text())
props={
  "undergroundhole_eggs_1": "/Game/StaticMeshes/Cavern/undergroundhole_eggs_1",
  "F_SpiderWalkSouth": "/Game/Flipbooks/EnemyNpcFlipbooks/OverWorld/DeepHeremus/Spider/F_SpiderWalkSouth",
  "F_SpiderIdle": "/Game/Flipbooks/EnemyNpcFlipbooks/SideViewBattler/DeepHeremus/Spider/F_SpiderIdle",
  "RediitManInWeb_Sprite_0": "/Game/Flipbooks/OverWorldNpcs/CultMan/RediitManInWeb_Sprite_0",
  "undergroundhole_entrance_1": "/Game/StaticMeshes/Cavern/undergroundhole_entrance_1"
}
folder='Silk Hollow/'
def log(*args):
    u.log('SILK '+str(args))
def asset(path):
    obj=L.load_asset(path)
    assert obj,path
    return obj
def mesh(tag):
    return asset(dest+'/SM_DH_'+tag)

def import_assets():
    runpy.run_path(str(here/'ImportStrata.py'))['run']()
    runpy.run_path(str(here/'PlaceWebs.py'))['import_silk']()
    take=runpy.run_path(str(here.parent/'Highway'/'Haulage'/'ImportHaulage.py'))['take']
    take.__globals__.update(src=here,dest=dest)
    mat=asset('/Game/Art/DeepHeremus/StatueTown/M_DH_StatueSquare')
    for tag,counts in breach['meshes'].items():
        path=dest+'/SM_DH_'+tag
        exists=L.does_asset_exist(path)
        obj=take('SM_DH_'+tag,'.fbx')
        if not exists:
            obj.set_material(0,mat)
            assert L.save_loaded_asset(obj,False)
        assert obj.get_material(0)==mat
        cv=S.get_convex_collision_count(obj)
        log(tag,cv,obj.get_bounds())
        assert cv==counts[1],tag

def spawn(cls,name,pos,group,angle=0,roll=0,scale=1.0):
    rot=u.Rotator(roll,0,angle)
    # A headless commandlet has no editor viewport for ActorFactory.
    if hasattr(u,'SilkBuilder'):
        a=u.SilkBuilder.place(E.get_editor_world(),cls,pos,rot)
    else:
        a=E.spawn_actor_from_class(cls,pos,rot)
    assert a,name
    a.set_actor_label('SH | '+name)
    a.set_folder_path(folder+group)
    if scale!=1:a.set_actor_scale3d(V(scale,scale,scale))
    return a

def solid(obj,name,pos,group,yaw=0,scale=1.,block=False,animate=False):
    a=spawn(u.StaticMeshActor,name,pos,group,yaw,0,scale)
    c=a.static_mesh_component
    if animate:c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(obj)
    c.set_collision_profile_name('BlockAll' if block else 'NoCollision')
    c.set_editor_property('generate_overlap_events',False)
    if block:
        cam=u.CollisionChannel.ECC_CAMERA
        kind=type(c.get_collision_response_to_channel(cam))
        c.set_collision_response_to_channel(cam,next(getattr(kind,k) for k in dir(kind) if k.endswith('IGNORE')))
    else:
        c.set_cast_shadow(name=='Silk_Weir')
    return a

def sprite(obj,name,pos,group,scale=1):
    flip=isinstance(obj,u.PaperFlipbook)
    a=spawn(u.PaperFlipbookActor if flip else u.PaperSpriteActor,name,pos,group,0,-18,scale)
    c=a.get_component_by_class(u.PaperFlipbookComponent if flip else u.PaperSpriteComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    if flip:c.set_flipbook(obj)
    else:c.set_sprite(obj)
    c.set_collision_profile_name('NoCollision')
    c.set_editor_property('generate_overlap_events',False)
    c.set_cast_shadow(False)
    return a

def caps(name,i,x,y,h,s,group):
    # Bottom-centre pivot sits just under the soil. Same tilt as the party sprites.
    a=sprite(asset(dest+'/S_DH_'+name),'Caps %d'%i,V(x,y,h-.65),group,s)
    c=a.get_component_by_class(u.PaperSpriteComponent)
    c.set_sprite_color(u.LinearColor(1.55,1.36,1.08,1))
    c.set_mobility(u.ComponentMobility.STATIC)
    return a

def light(label,x,y,z,palette):
    a=spawn(u.PointLight,label,V(x,y,z),'Lights')
    c=a.get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_cast_shadows(False)
    rgb,intensity,radius={
        'sand':((1.,.68,.28),5700,434),
        'caps':((1,.46,.097),4500,315),
        'sky':((.98,.79,.49),18900,714),
        'pool':((.22,.68,.76),19300,728),
        'honey':((1,.62,.28),6300,830),
        'queen':((1,.6,.38),18800,775),
        'gold':((1,.71,.38),5100,654)}[palette]
    c.set_light_color(u.LinearColor(*rgb))
    c.set_intensity(intensity)
    c.set_attenuation_radius(radius)
    return a

def tile_map(walls):
    # These are ordinary, editable TileMapRuntime actors. Index 0 is the default brush.
    pitch=layout['pitch']
    a=spawn(u.TileMapTerrainActor,'Silk_Walls' if walls else 'Silk_Floor',
        V(-pitch*.5,-pitch*.5,0 if walls else -pitch),'Terrain')
    a.set_editor_property('grid_size',pitch)
    # Keep each shadow-casting HISM below UE4's 2,000 cm pre-shadow limit.
    a.set_editor_property('chunk_size',10)
    a.set_editor_property('use_continuous_terrain_prototype',False)
    a.set_editor_property('block_mesh',mesh('Silk_Walls' if walls else 'Silk_Floor'))
    palette,lookup,points,types,turns=[],{},[],[],[]
    def brush(tag,z,material):
        key=(tag,z,material)
        if key not in lookup:
            d=u.TileMapTileDefinition()
            name=('%s  %s  %+d cm'%(tag,material,z))
            d.set_editor_property('tile_name',name)
            d.set_editor_property('mesh',mesh('Silk_'+tag))
            d.set_editor_property('material_override',asset(dest+'/M_DH_Silk'+material))
            d.set_editor_property('pivot_offset',V(0,0,z*100./pitch))
            palette.append(d)
            lookup[key]=len(palette)
        return lookup[key]
    if walls:
        for tag in ('Walls','Crag','Spire','Shelf','Outcrop','Lip','Drop'):brush(tag,0,'Shale')
        for x,y,z,tag,q in layout['edges']:
            points.append(u.IntVector(x,-y,0))
            types.append(brush(tag,z,'Shale'))
            turns.append(q)
    else:
        for z in [0,-72,72]:
            for surface in layout['surfaces']:brush('Floor',z,surface)
        for x,y,k,tag,t,_ in layout['floor']:
            points.append(u.IntVector(x,-y,0))
            types.append(brush(tag,k*72,layout['surfaces'][t]))
            turns.append(0)
    a.set_editor_property('tile_palette',palette)
    assert u.TileMapLayoutLibrary.add_terrain_cells(a,points,types,turns)
    assert len(a.get_editor_property('occupied_blocks'))==len(points)
    log('terrain',a.get_actor_label(),len(points),len(palette))
    return a

def cave_grade(pos=None,group='Lights',name='Cavern light',extent=(4600,11100,2010)):
    # Bounded to the streamed chamber. Deep Heremus retains its own lighting after a return.
    a=spawn(u.PostProcessVolume,name,V(0,-9100,310) if pos is None else pos,group)
    _,e=a.get_actor_bounds(False)
    log('volume',e.to_tuple())
    assert min(e.to_tuple())>0
    a.set_actor_scale3d(V(*(n/r for n,r in zip(extent,e.to_tuple()))))
    a.set_editor_property('unbound',False)
    a.set_editor_property('priority',820.)
    v=a.get_editor_property('settings')
    for name,value in dict(white_temp=6370.,white_tint=0.,color_grading_intensity=0.,
        color_gain=u.Vector4(.89,1.02,1.14,1.04),color_saturation=u.Vector4(1,1,1,1.015),
        color_gamma=u.Vector4(1,1,1,1.035),scene_color_tint=u.LinearColor(.9,.99,1.06,1.)).items():
        v.set_editor_property('override_'+name,True)
        v.set_editor_property(name,value)
    a.set_editor_property('settings',v)

def build_cave(encounters=None):
    log('loading room')
    live_encounters=False
    if L.does_asset_exist(room):
        assert E.load_level(room)
        old=[a for a in E.get_all_level_actors() if str(a.get_folder_path()).startswith(folder)]
        # The placed EnemyNPCs reference authored patrol paths and the battle scene.
        # Keep both sides of those links when rebuilding the scenery.
        for a in old:
            if str(a.get_folder_path()).startswith(folder+'Battle Grotto'):continue
            if a.actor_has_tag('SilkSpider'):
                live_encounters=True
                continue
            if isinstance(a,u.ReditusWebTrap) or str(a.get_folder_path())==folder+'Spiders':continue
            assert E.destroy_actor(a)
    else:
        assert E.new_level(room)
    log('room ready')
    tile_map(False)
    tile_map(True)
    solid(mesh('Silk_Weir'),'Silk_Weir',V(),'Silk')
    cave_grade()
    entries=layout['props']+[['undergroundhole_entrance_1',478,-18688,-9,.49,0,'Way out']]
    for i,(name,x,y,h,s,angle,group) in enumerate(entries):
        if (live_encounters or encounters) and name=='F_SpiderWalkSouth':continue
        if name in ('SilkLantern','SilkBells','SilkHoney'):
            caps(name,i,x,y,h,s,group)
            if i%2==0:light('Caps light %d'%i,x,y-18,h-3+91*s,'caps')
            continue
        obj=asset(props[name])
        label='%02d %s'%(i,name)
        if isinstance(obj,u.StaticMesh):
            b=obj.get_bounds()
            ox,oy=b.origin.x*s,b.origin.y*s
            t=math.radians(angle)
            pos=V(x-ox*math.cos(t)+oy*math.sin(t),y-ox*math.sin(t)-oy*math.cos(t),h-(b.origin.z-b.box_extent.z)*s)
            solid(obj,label,pos,group,angle,s)
        else:
            a=sprite(obj,label,V(x,y,h),group,s)
            if name=='RediitManInWeb_Sprite_0':
                p,e=a.get_actor_bounds(False)
                a.set_actor_location(V(x,y,h+(72 if x>0 else -72)-1-(p.z-e.z)),False,True)
    for i,(x,y,color) in enumerate(layout['lamps']):
        light('%02d %s'%(i,color),x*240,-y*240,241,color)
    light('Daylight - return',0,32,147,'gold')
    light('Daylight - upper trail',478,-18572,176,'gold')
    # One overlap plane below all open shafts. Normal walking and jumping never touch it.
    hurt=u.load_class(None,'/Game/TurnBasedJRPGTemplate/Blueprints/Interactables/BP_DamageOnTouch.BP_DamageOnTouch_C')
    trigger=spawn(hurt,'Fall recovery',V(0,-9200,-350),'Hazards')
    trigger.get_component_by_class(u.BoxComponent).set_box_extent(V(3830,9900,46),False)
    fx=asset(dest+'/P_DH_SilkSandfall')
    for n,(x,y,z) in enumerate(layout['falls']):
        actor=spawn(u.Emitter,'Sandfall %02d'%(n+1),V(x*240,-y*240,z),'Sandfalls')
        comp=actor.get_component_by_class(u.ParticleSystemComponent)
        comp.set_template(fx)
        comp.set_editor_property('auto_activate',True)
        comp.set_editor_property('ld_max_draw_distance',2400.)
    if encounters:encounters(layout)
    if live_encounters or encounters:
        runpy.run_path(str(here/'PlaceWebs.py'))['place']()
    assert E.save_current_level()
    log('cave saved',len(E.get_all_level_actors()))


def place_entrance():
    assert E.load_level(surface)
    actors={a.get_actor_label():a for a in E.get_all_level_actors()}
    assert not any(isinstance(a,u.SilkHollowEntrance) for a in actors.values())
    ground=actors['Mountain'].get_component_by_class(u.PaperTileMapComponent)
    origin=V(15241,-15008,1766)
    for x in range(4):
        for y in range(4):
            p=ground.get_tile_center_position(14+x,82+y,0,True)
            assert abs(p.x-origin.x-64*x+96)<1 and abs(p.y-origin.y-64*y+96)<1 and abs(p.z-origin.z)<1
    log('surface',origin)
    cfg=spawn(u.SilkHollowEntrance,'Silk Hollow entrance',origin,'Collapse')
    seqname='LS_SilkCollapse'
    seqpath=dest+'/'+seqname
    assert not L.does_asset_exist(seqpath)
    seq=u.AssetToolsHelpers.get_asset_tools().create_asset(seqname,dest,u.LevelSequence,u.LevelSequenceFactoryNew())
    assert seq
    parts=[]
    for i,offset in enumerate(breach['offsets']):
        parts.append(solid(mesh('Silk_Slab%d'%i),'Slab %02d'%(i+1),origin+V(*offset),'Collapse',animate=True))
    solid(mesh('Silk_Rim'),'Shaft and loose silk',origin,'Clues')
    webbed=asset(props['RediitManInWeb_Sprite_0'])
    for i,offset in enumerate(breach['rediits']):
        sprite(webbed,'Ensnared Rediit %d'%(i+1),origin+V(*offset),'Clues',1.16)
    guide=solid(asset('/Engine/BasicShapes/Cube'),'Fall guide',origin,'Collapse',scale=.01,animate=True)
    guide.set_actor_hidden_in_game(True)
    guide.static_mesh_component.set_visibility(False)
    for key,obj in dict(terrain=actors['Mountain'],support=actors['Cube'],fragments=parts,fall_guide=guide,
                        collapse=seq,rumble=asset('/Game/StarterContent/Audio/Collapse_Cue'),
                        dust=asset('/Game/Particles/P_Dust')).items():
        cfg.set_editor_property(key,obj)
    assert cfg.bake_collapse()
    log('baked',seq.get_path_name())
    assert L.save_loaded_asset(seq,False)
    assert E.save_current_level()
    log('entrance saved',len(E.get_all_level_actors()))
