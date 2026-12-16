"""Apply or verify the west pass in the open Heremus level. Does not save the map."""
import unreal as u
from pathlib import Path
from random import Random
from collections import Counter
import json, math

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
TMP=ROOT/'Saved/Temp/WestWorks/RenderingStudy'
TMP.mkdir(parents=True,exist_ok=True)
D='/Game/Art/Heremus/WestWorks'
R=D+'/Refit'
E,L,S=u.EditorLevelLibrary,u.EditorAssetLibrary,u.EditorStaticMeshLibrary
plan=json.loads((ROOT/'ArtSource/WestWorks/WestActors.json').read_text(encoding='utf-8-sig'))
machines=dict(plan['replaced'],**{name:item[1] for name,item in plan['added'].items()})
keys=['Shale1','Shale2','Shale3','DryGrass1','DryGrass2']
prefix='WW scree '
def log(msg):u.log('WESTART '+str(msg))
def load(path):
    obj=L.load_asset(path)
    assert obj,path
    return obj
def lookup():return {a.get_name():a for a in E.get_all_level_actors()}
def dirty():return [o.get_name() for o in u.EditorLoadingAndSavingUtils.get_dirty_map_packages()]
def snapshot(actors):
    result={}
    for name,a in actors.items():
        if a.get_actor_label().startswith(prefix):continue
        record=[a.get_actor_location().to_tuple(),a.get_actor_rotation().to_tuple(),a.get_actor_scale3d().to_tuple()]
        if isinstance(a,u.StaticMeshActor):
            c=a.static_mesh_component
            record.extend([str(c.get_collision_profile_name()),str(c.get_collision_enabled())])
            if name not in machines:record.append(str(c.get_editor_property('static_mesh')))
        if isinstance(a,u.LandscapeProxy) and name!='Landscape_1':
            record.append(str(a.get_editor_property('landscape_material')))
        if isinstance(a,u.LevelSequenceActor):
            seq=a.get_sequence()
            record.append(seq.get_path_name() if seq else None)
        result[name]=record
    return result
def trace(start,end,ignore=()):
    r=u.SystemLibrary.line_trace_single(world,u.Vector(*start),u.Vector(*end),u.TraceTypeQuery.TRACE_TYPE_QUERY1,
              False,list(ignore),u.DrawDebugTrace.NONE,True)
    if r:
        data=r.to_tuple()
        if data[9]:return data[5].z,data[9].get_name(),data[7].z,data[3]
def sample(x,y):return trace((x,y,2800),(x,y,-1900))
def grid():
    return {(x,y):sample(x,y) for x in range(-22000,-8600,100) for y in range(-10200,-4100,100)}
def crossing():
    pawn=L.load_blueprint_class('/Game/TurnBasedJRPGTemplate/Blueprints/PlayerPawns/BP_OdinCharacter')
    cap=u.get_default_object(pawn).get_component_by_class(u.CapsuleComponent)
    r,hh=cap.get_scaled_capsule_size()
    result={}
    for x in range(-21510,-21279,36):
        z=878.3+hh
        hit=u.SystemLibrary.capsule_trace_single_by_profile(world,u.Vector(x,-7020,z),u.Vector(x,-8140,z),
            r,hh,cap.get_collision_profile_name(),False,[],u.DrawDebugTrace.NONE,True)
        result[x]=hit.to_tuple()[9].get_name() if hit and hit.to_tuple()[9] else None
    assert all(result[x] is None for x in [-21438,-21402,-21366]),result
    return result
def slopes(heights,land):
    # Look for overlapping geometry specifically on the steep, exposed faces.
    candidates=[]
    near=Counter()
    for (x,y),a in heights.items():
        if not a or a[1] not in ground or a[2]<.87:continue
        for dx,dy in ((100,0),(-100,0),(0,100),(0,-100)):
            h=heights.get((x+dx,y+dy))
            if not h or h[1] not in ground or abs(a[0]-h[0])<86:continue
            candidates.append((x,y,dx,dy))
            if a[0]+135<h[0]:
                z=(a[0]+h[0])*.5
                p,q=(x,y,z),(x+dx,y+dy,z)
                face=trace(p,q)
                if face and face[1]=='Landscape_1':
                    alt=trace(p,q,[land])
                    if alt and abs(alt[3]-face[3])<2:near[alt[1]]+=1
            break
    log(('edges available',len(candidates),'overlapping cliff hits',dict(near)))
    return candidates
def positions(heights,land,actors):
    rng=Random(119301)
    avoid=[a.get_actor_location().to_tuple() for n,a in actors.items() if any(
        term in (n+' '+a.get_actor_label()).lower() for term in ('chest','enemy','door','randomfind','interact','portal','questnpc','teleport','bandit'))]
    candidates=slopes(heights,land)
    rng.shuffle(candidates)
    centers=[]
    placed=[]
    for x,y,dx,dy in candidates:
        if len(centers)>=46:break
        if x<-20850 and y<-6600 or x>=-8850:continue
        if any((x-cx)**2+(y-cy)**2<465**2 for cx,cy in centers):continue
        if any((x-px)**2+(y-py)**2<300**2 for px,py,_ in avoid):continue
        z=heights[x,y][0]
        if z<-775:continue
        main=rng.choices(keys,[22,33,10,24,11])[0]
        cluster=[]
        for attempt in range(rng.randrange(4,7)):
            k=main if attempt==0 else rng.choice(['Shale1','DryGrass1','Shale1','DryGrass2','Shale2'])
            s=rng.uniform(.76,1.24) if attempt==0 else rng.uniform(.56,1.04)
            rad=s*dict(Shale1=13,Shale2=25,Shale3=41,DryGrass1=12,DryGrass2=14)[k]
            along=rng.uniform(-107,107) if attempt else rng.uniform(-16,16)
            back=rng.uniform(-14,77) if attempt else rng.uniform(0,20)
            xx=x+(along*dy-back*dx)*.01
            yy=y+(-along*dx-back*dy)*.01
            if any((xx-px)**2+(yy-py)**2<(rad+rr)**2 for px,py,rr in cluster):continue
            h=sample(xx,yy)
            if not h or h[1] not in ground or abs(h[0]-z)>27 or h[2]<.9:continue
            ring=[sample(xx+i*rad,yy+j*rad) for i,j in [(0,1),(1,0),(0,-1),(-1,0)]]
            if any(not p or p[1] not in ground or abs(p[0]-h[0])>max(4,rad*.26) for p in ring):continue
            grass=k.startswith('Dry')
            loc=(xx,yy,h[0]-(.1 if grass else rad*.13))
            angle=rng.uniform(-28,26) if grass else rng.uniform(-180,180)
            cluster.append((xx,yy,rad))
            placed.append((k,loc,angle,s))
        if cluster:centers.append((x,y))
    log(('groups',len(centers),'plants and stones',Counter(v[0] for v in placed)))
    assert len(placed)>35
    return placed
def weights(a):
    values={}
    for c in sorted(a.get_components_by_class(u.LandscapeComponent),key=lambda v:v.get_world_location().x):
        x,y,z=c.get_world_location().to_tuple()
        for l in ['pathblend','MountainTopBlend','MountainSideBlend','MountainEdge','MountainSideYZ',
                  'MoutainPathBlendAutoXZ','MoutainEdgeXZ','MoutainTopBlendAutoXZ','MountainEdgeYZAuto']:
            values.setdefault(l,[]).extend(round(c.editor_get_paint_layer_weight_by_name_at_location(
                u.Vector(x+100*i,y+100*j,z),l),3) for j in range(2,126,8) for i in range(2,126,8))
    return values
def slots(mesh):
    return {S.get_lod_material_slot(mesh,l,i) for l in range(S.get_lod_count(mesh)) for i in range(mesh.get_num_sections(l))}
def place(items,meshes):
    for n,(key,loc,angle,s) in enumerate(items):
        a=E.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*loc),u.Rotator(roll=0,pitch=0,yaw=angle))
        a.set_actor_label(prefix+'%03d '%n+key)
        a.set_folder_path('Heremus West/Ground cover')
        c=a.static_mesh_component
        c.set_collision_profile_name('NoCollision')
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        a.set_actor_enable_collision(False)
        c.set_editor_property('static_mesh',meshes[key])
        a.set_actor_scale3d(u.Vector(s,s,s))
def check(actors,meshes,mats,field,test):
    for n,k in machines.items():
        c=actors[n].static_mesh_component
        assert c.get_editor_property('static_mesh')==meshes[k],n
        assert all(c.get_material(j)==mats[k] for j in slots(meshes[k])),n
        if n in plan['added']:assert str(c.get_collision_profile_name())=='NoCollision',n
    assert actors['Landscape_1'].get_editor_property('landscape_material')==field
    clumps=Counter()
    for a in actors.values():
        if not a.get_actor_label().startswith(prefix):continue
        c=a.static_mesh_component
        k=c.get_editor_property('static_mesh').get_name()[6:]
        assert k in keys and c.get_editor_property('static_mesh')==meshes[k]
        assert c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION and a.get_actor_location().x<-8500
        if k.startswith('DryGrass'):
            assert c.get_material(0).get_name()=='MI_WW_DryGrass'
        clumps[k]+=1
    if not test:assert sum(clumps.values())>35,clumps
    return clumps
def run(test=False,verify=False):
    global world,ground
    assert not E.get_pie_worlds(False)
    if test or verify:assert E.load_level('/Game/maps/Heremus')
    world=E.get_editor_world()
    assert world.get_name()=='Heremus'
    before_dirty=dirty()
    log(('dirty before',before_dirty))
    actors=lookup()
    assert set(machines)<=set(actors),set(machines)-set(actors)
    land=actors['Landscape_1']
    assert land.get_actor_label()=='Landscape1'
    ground={'Landscape_1'}|{n for n,a in actors.items() if n in ['StaticMesh5','StaticMesh6','StaticMesh8','StaticMesh9'] and isinstance(a,u.StaticMeshActor) and '/Game/TileMapBakes/' in str(a.static_mesh_component.get_editor_property('static_mesh'))}
    u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([R,D+'/Landscape'],True)
    meshes={k:load((D+'/Meshes/' if k=='Crawler' else R+'/')+'SM_WW_'+k) for k in sorted(set(machines.values())|set(keys))}
    field=load(D+'/Landscape/MI_Field_HeremusMine')
    mats={k:mesh.get_material(0) for k,mesh in meshes.items()}
    mats['Crawler']=load(R+'/M_WW_CrawlerSteel')
    for k,mesh in meshes.items():
        assert slots(mesh)=={0},(k,slots(mesh))
        assert mats[k] and mats[k].get_path_name().startswith(R+'/'),k
    initial=snapshot(actors)
    paint=weights(land)
    heights=grid()
    lane=crossing()
    if test:
        (TMP/'precheck.json').write_text(json.dumps({'paint':paint,'lane':lane,'heights':{str(k):v for k,v in heights.items()}}))
    if verify:
        base=json.loads((TMP/'precheck.json').read_text())
        assert paint==base['paint']
        assert lane=={int(n):v for n,v in base['lane'].items()}
        assert {str(k):list(v) if v else None for k,v in heights.items()}==base['heights']
    log(('baseline',len(initial),lane))
    old=[a for a in actors.values() if a.get_actor_label().startswith(prefix)]
    if not verify:
        for n,k in machines.items():
            c=actors[n].static_mesh_component
            assert c.get_editor_property('static_mesh').get_name()=='SM_WW_'+k,n
            assert actors[n].get_actor_location().x<-8500,n
        assert land.get_editor_property('landscape_material').get_name() in ['M_WestWorks_Landscape',field.get_name()]
        items=[] if old else positions(heights,land,actors)
        selection=[] if test else E.get_selected_level_actors()
        with u.ScopedEditorTransaction('Western Heremus mill, mine and scree'):
            for n,k in machines.items():
                a=actors[n]
                c=a.static_mesh_component
                a.modify()
                c.modify()
                if k!='Crawler':c.set_editor_property('static_mesh',meshes[k])
                c.set_material(0,mats[k])
            land.modify()
            land.set_editor_property('landscape_material',field)
            # UE4's editor actor factory requires an interactive editor world.
            if not test:
                place(items,meshes)
                import runpy
                runpy.run_path(str(ROOT/'ArtSource/WestWorks/PreviewHeremus.py'))
        if not test:E.set_selected_level_actors(selection)
    after=lookup()
    counts=check(after,meshes,mats,field,test)
    post=snapshot(after)
    if not test:
        grade=[a for a in after.values() if a.get_actor_label()=='WW HD-2D | West preview']
        assert len(grade)==1 and not grade[0].get_editor_property('unbound')
        pos,bounds=grade[0].get_actor_bounds(False)
        assert pos.x+bounds.x+grade[0].get_editor_property('blend_radius') < -8500
    changed=[n for n in initial if initial[n]!=post.get(n)]
    assert not changed,changed[:12]
    assert paint==weights(land),'paint weights changed'
    final=grid()
    delta=[k for k in heights if heights[k]!=final[k]]
    assert not delta,(len(delta),[(k,heights[k],final[k]) for k in delta[:3]])
    assert lane==crossing()
    report=dict(dirtyBefore=before_dirty,dirtyAfter=dirty(),placements=len(machines),cover=counts,
                actorsBefore=len(actors),actorsAfter=len(after),sequences=sum(isinstance(a,u.LevelSequenceActor) for a in after.values()),
                landscapeSamples=len(paint['pathblend']),traces=len(final),changedHeights=len(delta),lanes=lane,
                landscape=field.get_path_name(),level=world.get_path_name())
    state='verified' if verify else 'test' if test else 'status'
    (TMP/('refit_'+state+'.json')).write_text(json.dumps(report,indent=2))
    comparable={str(x)+','+str(y):[round(h[0],1),h[1]] for (x,y),h in final.items() if h}
    (TMP/('grid_'+state+'.json')).write_text(json.dumps(comparable))
    log(('passed',state,report))
if __name__=='__main__':run()
