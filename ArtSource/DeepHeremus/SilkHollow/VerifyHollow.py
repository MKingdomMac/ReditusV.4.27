"""Read-only UE 4.27 commandlet checks. Loads Silk Hollow and then Deep Heremus."""
import unreal as u,json,runpy
from pathlib import Path
E,V=u.EditorLevelLibrary,u.Vector
assert E.load_level('/Game/maps/SilkHollow')
world=E.get_editor_world()
level_actors=E.get_all_level_actors()
actors={a.get_actor_label():a for a in level_actors}
spiders=[a for a in level_actors if a.actor_has_tag('SilkSpider')]
scene,=[a for a in level_actors if a.actor_has_tag('SilkBattleScene')]
assert scene.get_class().get_name()=='BP_BattleSceneActor_C' and scene.get_editor_property('staticCamera')
for side in ('playerSpawnLocations','enemySpawnLocations'):
    markers=scene.get_editor_property(side)
    assert len(markers)==4 and all(markers),side
units=0
layout=json.loads(Path(__file__).with_name('Layout.json').read_text())
assert len(spiders)==len(layout['sites']) and not any('F_SpiderWalkSouth' in label for label in actors)
patrol_art={'AraneaOverworldAnimBp_C':'Spider','EmberSkitterOverworldAnimBp_C':'EmberSkitter',
            'SilkweaverOverworldAnimBp_C':'Silkweaver'}
seen=set()
for a in spiders:
    assert a.get_editor_property('battle')==scene,a.get_actor_label()
    slots=a.get_editor_property('TableEnemySpawns')
    assert 0<len(slots)<=len(scene.get_editor_property('enemySpawnLocations')),a.get_actor_label()
    units+=len(slots)
    path=a.get_editor_property('PatrolPath')
    assert path and len(path.get_editor_property('PathPoints'))>=2,a.get_actor_label()
    pixel=a.get_component_by_class(u.Pixel2DComponent)
    assert pixel and pixel.get_editor_property('sprite_anim_instance') and pixel.get_flipbook()
    variant=patrol_art[pixel.get_editor_property('sprite_anim_instance').get_name()]
    seen.add(variant)
    assert pixel.get_flipbook().get_path_name().startswith('/Game/Flipbooks/EnemyNpcFlipbooks/OverWorld/DeepHeremus/'+variant+'/')
    assert a.get_actor_label().replace('Aranea','Patrol') in actors
assert seen==set(patrol_art.values())
u.log('SILK Battle Grotto verified {} patrols, {} table slots and both spawn teams'.format(len(spiders),units))
for a in actors.values():
    if a.get_actor_label().startswith('SH | Silk_'):u.log("SILK Bounds "+a.get_actor_label()+str(a.get_actor_bounds(False)))
routing=runpy.run_path(str(Path(__file__).with_name('Brood.py')))
walk=layout['walk']
tiles={(x,y):(shape,h) for x,y,k,shape,t,h in layout['floor']}
for name,expected in [('Floor',len(walk)),('Walls',len(layout['edges']))]:
    a=actors['SH | Silk_'+name]
    assert isinstance(a,u.TileMapTerrainActor)
    assert a.get_editor_property('chunk_size')==10
    assert len(a.get_editor_property('occupied_blocks'))==expected
    assert a.get_editor_property('generate_collision') and not a.get_editor_property('use_continuous_terrain_prototype')
    assert all(d.get_editor_property('mesh') and d.get_editor_property('material_override') for d in a.get_editor_property('tile_palette'))
# Check the real material inputs on the floor, its slopes and each mushroom variant.
materials=u.MaterialEditingLibrary
def input_node(mat,prop):
    node=materials.get_material_property_input_node(mat,getattr(u.MaterialProperty,'MP_'+prop))
    assert node,(mat,prop)
    return node
def verify_normal(t,kind):
    assert t.get_name()=='T_DH_Silk'+kind+'_N'
    assert t.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_NORMALMAP
    assert not t.get_editor_property('srgb') and t.get_editor_property('filter')==u.TextureFilter.TF_NEAREST
def check_matte(mat):
    c=input_node(mat,'SPECULAR')
    assert abs(c.get_editor_property('r')-.035)<.0001
    return input_node(mat,'ROUGHNESS')
checked=set()
for title in ('SH | Silk_Floor','SH | Silk_Walls'):
    for tile in actors[title].get_editor_property('tile_palette'):
        mat=tile.get_editor_property('material_override')
        if mat.get_name() in checked:continue
        kind=mat.get_name()[len('M_DH_Silk'):]
        sample_node=input_node(mat,'NORMAL')
        verify_normal(sample_node.get_editor_property('texture'),kind)
        assert sample_node.get_editor_property('sampler_type')==u.MaterialSamplerType.SAMPLERTYPE_NORMAL
        if kind!='Shale':
            orm=check_matte(mat).get_editor_property('texture')
            assert orm.get_name()=='T_DH_Silk'+kind+'_ORM'
            assert orm.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_MASKS
            assert not orm.get_editor_property('srgb')
        checked.add(mat.get_name())
assert checked=={'M_DH_Silk'+kind for kind in layout['surfaces']+['Shale']}
u.log('SILK terrain normal inputs and dry earth checked '+str(sorted(checked)))
def sample(x,y):
    hit=u.SystemLibrary.line_trace_single(world,V(x,y,100),V(x,y,-80),u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,spiders,u.DrawDebugTrace.NONE,True)
    if hit and hit.to_tuple()[9] and hit.to_tuple()[9].get_actor_label()=='SH | Silk_Floor':
        return hit.to_tuple()[5].z
    return -999
webs=runpy.run_path(str(Path(__file__).with_name('CheckWebs.py')))['webs']
silk=u.EditorAssetLibrary.load_asset('/Game/Art/DeepHeremus/SilkHollow/M_DH_WebSilk')
assert silk and silk.get_editor_property('blend_mode')==u.BlendMode.BLEND_TRANSLUCENT
assert silk.get_editor_property('two_sided') and not silk.get_editor_property('disable_depth_test')
assert input_node(silk,'EMISSIVE_COLOR')==input_node(silk,'OPACITY')
assert isinstance(input_node(silk,'OPACITY'),u.MaterialExpressionCustom)
styles={getattr(u.SilkWeave,art.upper()):u.EditorAssetLibrary.load_asset('/Game/Art/DeepHeremus/SilkHollow/MI_DH_WebSilk_'+art)
        for art in ('Orb','Veil','Torn')}
for child in styles.values():
    assert isinstance(child,u.MaterialInstanceConstant) and child.get_editor_property('parent')==silk
assert {trap.get_editor_property('weave') for trap in webs}==set(styles)
def expected(i,j,dx,dy):
    shape,h=tiles[i,j]
    a,b=layout['slopes'][shape]
    return h+.3*(a*dx+b*dy)
def valid(i,j):
    for dx,dy in [(0,0),(118,0),(-118,0),(0,118),(0,-118)]:
        if abs(sample(i*240+dx,-j*240-dy)-expected(i,j,dx,dy))>1.:return False
    return True
bad=[p for p in tiles if not valid(*p)]
u.log('SILK floor checks '+str((len(tiles)*5,len(bad),bad[:7])))
assert not bad and all(abs(sample(x,y))<1 for x,y in [(0,-285),(478,-18520),(0,65)])
def sweep(a,b):
    hit=u.SystemLibrary.capsule_trace_single(world,a,b,42,88,u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,spiders,u.DrawDebugTrace.NONE,True)
    assert not hit or not hit.to_tuple()[9],(a.to_tuple(),b.to_tuple(),hit.to_tuple())
count=0
for i,j in tiles:
    for dx,dy in [(1,0),(0,1)]:
        if (i+dx,j+dy) not in tiles:continue
        z=expected(i,j,dx*120,dy*120)
        assert abs(z-expected(i+dx,j+dy,-dx*120,-dy*120))<.1
        edge=V((i+dx*.5)*240,-(j+dy*.5)*240,z+94)
        sweep(V(i*240,-j*240,tiles[i,j][1]+94),edge)
        sweep(edge,V((i+dx)*240,-(j+dy)*240,tiles[i+dx,j+dy][1]+94))
        count+=1
u.log('SILK walkable connections '+str(count))
# Two guarded bends, one clear walking option and clear lips at every jump.
for tag,(x,y,art,yaw,width) in routing['DETOURS'].items():
    trap=actors['SH | Web '+tag]
    path=actors['SH | Patrol '+tag]
    spider,=[a for a in spiders if a.get_editor_property('PatrolPath')==path]
    pos=trap.get_actor_location()
    assert abs(pos.x-240*x)<1 and abs(pos.y+240*y)<1
    assert abs(trap.get_actor_rotation().yaw-yaw)<.1 and abs(trap.get_actor_scale3d().x-width)<.01
    assert trap.get_editor_property('weave')==getattr(u.SilkWeave,art.upper())
    home=spider.get_actor_location()
    gx,gy=next((i,j) for t,i,j,p in layout['sites'] if t==tag)
    for p in (home,path.get_actor_location()):
        assert abs(p.x-gx*240)<1 and abs(p.y+gy*240)<1
    patrol=path.get_editor_property('PathPoints')
    assert len(patrol)==4
    for p in patrol:
        corner=path.get_actor_transform().transform_location(p)
        assert abs(sample(corner.x,corner.y)-pos.z)<2
        sweep(V(corner.x,corner.y,pos.z+94),V(pos.x,pos.y,pos.z+94))
for i,j in layout['gaps']:
    for dx,dy in [(0,1),(0,-1),(1,0),(-1,0)]:
        if (i+dx,j+dy) not in tiles or (i-dx,j-dy) not in tiles:continue
        for a in webs+spiders:
            p=a.get_actor_location()
            assert (p.x-(i+dx)*240)**2+(p.y+(j+dy)*240)**2>450**2,(a,i,j)
assert set(routing['DETOURS'])=={'Overlook','Shelf'}
# Trace the southern route from the west approach to the east landing.
bend=[(-2,j) for j in (35,34,33)]+[(i,32) for i in range(-2,3)]+[(2,j) for j in (33,34,35)]
for i,j in bend:
    assert (i,j) in tiles
    for a in webs+spiders:
        p=a.get_actor_location()
        assert (p.x-i*240)**2+(p.y+j*240)**2>450**2,(a,i,j)
u.log('SILK checked two guarded detours, open Spillway bend and clear jump lips')
# Sweep a complete ring around every spider. Include the space behind the boss.
import math
for name,x,y,z,scale,angle,group in layout['props']+[('F_Spider'+t,x*240,-y*240,0,1.,0,'Encounters') for t,x,y,p in layout['sites']]:
    if not name.startswith('F_Spider'):continue
    # A two-tile ledge has a 240 cm half-width. Allow room for the capsule.
    narrow=name[len('F_Spider'):] in routing['DETOURS']
    r=180 if narrow else (310 if name=='F_SpiderIdle' else 220)
    floor=sample(x,y)
    pts=[V(x+r*math.cos(k*math.pi/16),y+r*math.sin(k*math.pi/16),floor+94) for k in range(33)]
    for a,b in zip(pts,pts[1:]):
        assert abs(sample(a.x,a.y)-floor)<1,(name,a.to_tuple(),floor,sample(a.x,a.y))
        sweep(a,b)
    u.log('SILK clearance '+str((name,x,y,r)))
plants={i:p for i,p in enumerate(layout['props']) if p[0] in ('SilkLantern','SilkBells','SilkHoney')}
assert len(plants)==67 and len([a for a in actors if a.startswith('SH | Caps ') and 'light' not in a])==len(plants)
for i,(name,x,y,h,s,angle,group) in plants.items():
    a=actors['SH | Caps %d'%i]
    assert isinstance(a,u.PaperSpriteActor)
    c=a.get_component_by_class(u.PaperSpriteComponent)
    sp=c.get_sprite()
    assert sp.get_name()=='S_DH_'+name
    assert sp.get_editor_property('source_texture').get_name()=='T_DH_'+name
    assert sp.get_editor_property('sprite_collision_domain')==u.SpriteCollisionMode.NONE
    assert sp.get_editor_property('pivot_mode')==u.SpritePivotMode.BOTTOM_CENTER
    m=c.get_material(0)
    assert m==sp.get_editor_property('default_material') and m.get_name()=='M_DH_SilkLanterns',str(m)
    maps=sp.get_editor_property('additional_source_textures')
    assert len(maps)==1
    verify_normal(maps[0],name[len('Silk'):])
    norm=input_node(m,'NORMAL')
    assert isinstance(norm,u.MaterialExpressionSpriteTextureSampler) and norm.get_editor_property('sample_additional_textures')
    assert norm.get_editor_property('additional_slot_index')==0
    assert norm.get_editor_property('sampler_type')==u.MaterialSamplerType.SAMPLERTYPE_NORMAL
    assert abs(check_matte(m).get_editor_property('r')-.97)<.0001
    assert m.get_editor_property('blend_mode')==u.BlendMode.BLEND_MASKED
    assert input_node(m,'OPACITY_MASK') and input_node(m,'BASE_COLOR') and input_node(m,'EMISSIVE_COLOR')
    assert str(c.get_collision_profile_name())=='NoCollision' and not c.get_editor_property('generate_overlap_events')
    assert not c.get_editor_property('cast_shadow')
    p=a.get_actor_location()
    assert abs(p.x-x)<.1 and abs(p.y-y)<.1 and abs(p.z+.65-sample(x,y))<.5,(i,p.to_tuple(),sample(x,y))
    r=a.get_actor_rotation()
    assert abs(r.yaw)<.1 and abs(r.roll+18)<.1
    b,e=a.get_actor_bounds(False)
    assert 23*s<e.x<62*s and 24*s<e.z<62*s,(i,b.to_tuple(),e.to_tuple())
    if i%2==0:assert isinstance(actors['SH | Caps light %d'%i],u.PointLight)
u.log('SILK grounded Paper2D lanterns '+str(len(plants)))
for label,a in actors.items():
    if 'RediitManInWeb' in label:
        p,e=a.get_actor_bounds(False)
        assert abs(p.z-e.z-sample(p.x,p.y))<2
        u.log('SILK grounded '+label)
# Solve each branch independently, then sweep the corresponding route in the loaded level.
assert sum(a.get_class().get_name()=='BP_DamageOnTouch_C' for a in actors.values())==1
hurt=actors['SH | Fall recovery'].get_component_by_class(u.BoxComponent)
assert hurt.get_scaled_box_extent().y>=9750
for i,j in layout['gaps']+layout['holes']:
    assert sample(i*240,-j*240)<-900,(i,j)
    assert hurt.get_owner().get_actor_location().z < -210
for n in range(len(layout['falls'])):
    a=actors['SH | Sandfall %02d'%(n+1)]
    assert a.get_component_by_class(u.ParticleSystemComponent).get_editor_property('template').get_name()=='P_DH_SilkSandfall'
for side in (-1,1):
    for jumps in [True,False]:
        path=routing['solve'](walk,side,jumps)
        dist=routing['distance'](path)
        assert 120<=dist<=133 and path[-1]==(0,76)
        assert routing['solve'](walk,side,jumps,(2,77))
        u.log('SILK boss route side, jump, distance in tiles '+str((side,jumps,dist)))
available=set(map(tuple,walk))
for x,y in [(13,28),(12,52)]:
    assert all((x+i,y+j) in available for i in (-1,0,1) for j in (-1,0,1))
    assert routing['solve'](walk,0,False,(x,y))
for x,y in [(-13,j) for j in range(47,58)]+[(i,47) for i in range(-13,-4)]+[(i,57) for i in range(-13,-4)]:
    assert (x,y) in available
u.log('SILK checked both eastern pockets and western gallery')
u.log('SILK hazards and sandfalls verified')
assert E.load_level('/Game/maps/DeepHeremus')
A={a.get_actor_label():a for a in E.get_all_level_actors()}
e=A['SH | Silk Hollow entrance']
assert isinstance(e,u.SilkHollowEntrance)
u.log('SILK patrol and chase speed '+str((e.get_editor_property('patrol_speed'),e.get_editor_property('chase_speed'))))
assert e.get_editor_property('support')==A['Cube']
assert e.get_editor_property('terrain')==A['Mountain']
assert len(e.get_editor_property('fragments'))==9
for key in ('collapse','rumble','dust','fall_guide'):assert e.get_editor_property(key)
for idx in [1,2]:
    a=A['SH | Ensnared Rediit %d'%idx]
    c=a.get_component_by_class(u.PaperSpriteComponent)
    assert str(c.get_collision_profile_name())=='NoCollision'
    assert c.get_sprite() and c.get_sprite().get_name()=='RediitManInWeb_Sprite_0'
    u.log('SILK clue '+str((a.get_actor_location().to_tuple(),c.get_sprite().get_name())))
u.log('SILK MAIN VERIFIED '+str((len(A),e.get_actor_location().to_tuple(),e.get_editor_property('collapse').get_path_name())))
