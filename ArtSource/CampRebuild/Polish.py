"""Clear obsolete scenery from the new gate, rim and foreground in the staged map."""
from pathlib import Path
import runpy,math,random,json
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Layers.py')).items() if not k.startswith('_')})
def polish(world):
    assert world.get_path_name().startswith(root+'/NewRediitCampV2.')
    rng=random.Random(111)
    aa={nm(a):a for a in E.get_all_level_actors()}
    assert 'RBRimredsandstone' in aa
    loc={k:a.get_actor_location().to_tuple() for k,a in aa.items()}
    def mov(k,x,y,z=None,yaw=None):
        a=aa[k];a.modify()
        a.set_actor_location_and_rotation(V(x,y,z if z!=None else loc[k][2]),R(0,0,yaw) if yaw!=None else a.get_actor_rotation(),False,True)
    def shift(k,dx,dy,dz=0):
        x,y,z=loc[k];mov(k,x+dx,y+dy,z+dz)
    def decommission(k):
        a=aa[k];a.modify();a.set_folder_path('Rebuild/Legacy references')
        a.set_actor_enable_collision(False);a.set_actor_hidden_in_game(True)
        if isinstance(a,u.StaticMeshActor):setp(a.static_mesh_component,static_mesh=None,override_materials=[])
        else:
            for c in a.get_components_by_class(u.PrimitiveComponent):c.set_visibility(False,True)
    def add(name,x,y,z=-343,group='Public square',scale=1,yaw=0,block=False):
        a=spawn(world,u.StaticMeshActor,x,y,z,name,group)
        a.set_actor_rotation(R(0,0,yaw),True);a.set_actor_scale3d(V(*scale) if isinstance(scale,tuple) else V(scale,scale,scale))
        setp(a.static_mesh_component,static_mesh=mesh(name))
        a.static_mesh_component.set_collision_profile_name('BlockAll' if block else 'NoCollision')
        return a
    for k,a in aa.items():
        if k.startswith(('WeirdLookingThing','dead_log_Sprite')) or k in ['StaticMesh2','StaticMesh_17','CrabTrap_02_mdl_2','CrabTrap_02_mdl3'] or ('Trees_Sprite' in k and loc[k][1]<-11500):
            decommission(k)
    mov('PlayerStart_1',15060,-8430,-255)
    mov('RBThreshold',14650,-8425,-343,-48)
    aa['RBThreshold'].set_actor_enable_collision(False)
    mov('RBMineandhaulrails',25160,-7720)
    if 'MineCart5' in aa:mov('MineCart5',24970,-7420)
    for k,a in aa.items():
        if k.startswith('RCBench'):
            x,y,z=loc[k];mov(k,x+(x-18950)*.27,y+(y+6620)*.27)
            a.set_actor_scale3d(a.get_actor_scale3d()*1.22)
        if k.startswith('RCSM_Campfire_Rocks_Lit') or k=='SM_Well_2':
            a.modify();a.set_actor_scale3d(a.get_actor_scale3d()*(1.35 if k!='SM_Well_2' else 1.13))
    home=aa['RBHighPriesthouse']
    home.modify();home.set_actor_scale3d(V(1.12,1.05,1.19))
    rim=aa['RBRimredsandstone'];cells={}
    for t in rim.get_editor_property('occupied_blocks'):
        if t.y<5 or t.x<2 and t.y>19 or t.x>55 and t.y<17 or t.x>61:
            cells[t.x,t.y,t.z]='Mesa'+str(rng.randrange(2))
    assert E.destroy_actor(rim)
    layers(world,[('Rim | red sandstone',13700,-11550,-361,False,cells)])
    rim=next(a for a in E.get_all_level_actors() if a.get_actor_label()=='RB | Rim | red sandstone')
    rim.set_actor_scale3d(V(2,1.77,1.25))
    for x,y in [(15590,-5120),(17700,-6110),(20500,-5320),(21510,-7020),(15355,-9070),(25140,-5650),(18390,-9530)]:
        add('Bunting',x,y,group='Street lights',scale=1.17,yaw=rng.randrange(-16,17))
    for x,y in [(15410,-8490),(18020,-9060),(23020,-8970),(24690,-8970),(22400,-5450),(19120,-8130),(20820,-8130)]:
        add('WatchFire',x,y,group='Street lights',scale=1.18)
    for x,y in [(14560,-4310),(15500,-3590),(16120,-3850),(18720,-3630),(20920,-3530),(22740,-3490),(24880,-3890),(25260,-4680),(14540,-7820),(14320,-9130),(25630,-7320)]:
        for i in range(6):
            add('Outcrop'+str(rng.randrange(2)),x+rng.randrange(-280,281),y+rng.randrange(-81,84),-345,'Escarpment',rng.uniform(.85,2.08),rng.randrange(176))
    log('ridgeline',len(cells))

