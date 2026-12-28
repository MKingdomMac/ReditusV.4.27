"""Use TileMapEditor's continuous terrain for a low, open desert past the camp."""
from pathlib import Path
import runpy,math,random,json
globals().update({k:v for k,v in runpy.run_path(str(Path(__file__).parent/'Layers.py')).items() if not k.startswith('_')})
def horizon(world):
    assert world.get_path_name().startswith(root+'/NewRediitCampV2.')
    rng=random.Random(111)
    aa={nm(a):a for a in E.get_all_level_actors()}
    rim=next(a for a in aa.values() if a.get_actor_label()=='RB | Rim | red sandstone')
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
    assert isinstance(rim,u.TileMapTerrainActor)
    assert E.destroy_actor(rim)
    # The tile actor stays at native scale, one metre per cell in all three axes.
    # Match the existing ground at the edge, keeping a slight gap in height to avoid z-fighting.
    basin=next(a for a in aa.values() if a.get_actor_label()=='RB | Basin | painted desert')
    inside={(p.x,p.y) for p in basin.get_editor_property('occupied_blocks')}
    sand={}
    for i in range(-20,143):
        for j in range(-18,99):
            if (i,j) in inside:continue
            x=14150+i*100;y=-10850+j*100
            if 23100<x<24600 and -11200<y<-9200:continue
            sand[i,j,0]='Earth'
            # Intermittent, low dune crests, never a continuous wall. Leave the route behind the gate clear.
            d=math.sin(.16*i+.13*j)+.72*math.sin(.075*i-.32*j)+.24*math.cos(.4*j-.43*i)
            if y<-11300 or x<13500 or x>26900:
                if d>.36:sand[i,j,1]='Earth'
                if d>1.48 and y<-11600:sand[i,j,2]='Earth'
    layers(world,[('Dunes | west and north',14100,-10900,-443.1,False,sand)])
    dunes=next(a for a in E.get_all_level_actors() if a.get_actor_label()=='RB | Dunes | west and north')
    dunes.modify()
    m=L.load_asset(root+'/Art/M_RB_Dunes')
    assert m
    setp(dunes,default_terrain_material=m,continuous_chamfer_width=39.,continuous_chamfer_depth=49.,continuous_edge_irregularity=10.,continuous_edge_wavelength=382.,continuous_cliff_corner_radius=38.,use_continuous_terrain_prototype=True)
    assert dunes.get_editor_property('use_continuous_terrain_prototype')
    add('Sunset',19950,-12100,0,'Horizon')
    if 'Bricksnshitbitch33' in aa:decommission('Bricksnshitbitch33')
    for k,a in aa.items():
        if a==rim:continue
        x,y,z=loc[k]
        if k.startswith('RBArcade'):
            a.modify();a.set_actor_scale3d(V(1.42,1.41,1.49))
        if k.startswith('RBOlive'):
            a.modify();a.set_actor_scale3d(V(1.28,1.28,1.36))
        if k.startswith('RBMarigolds'):
            a.modify();a.set_actor_scale3d(V(1.15,1.18,1.16))
        if k=='RBMineandhaulrails':
            a.modify();a.set_actor_scale3d(V(1.27,1.28,1.32))
        if k.startswith('T_HeremusFoliage') and 24550<x<25850 and -8330<y<-7380:decommission(k)
    # The set dressing stops at the mine, which needs an embankment behind its timber entrance.
    for x,y,s in [(24636,-8152,1.71),(25004,-8320,1.84),(25460,-8285,2.08),(25680,-7920,1.65),(25760,-7630,.86)]:
        add('Shelf'+str(rng.randrange(3)),x,y,-354,'Mine',s,rng.randrange(-19,12))
    for i in range(50):
        x=rng.randint(14260,25800);y=rng.randint(-11420,-10255)
        if 22940<x<24750:continue
        add('Brush'+str(i%2),x,y,-342,'Windblown grass',rng.uniform(1.1,2.25),rng.randint(0,161))
    for i in range(63):
        x=rng.randint(14020,25820);y=rng.randint(-10115,-3560)
        if 18650<x<21450 and y<-7980:continue
        add('Gravel',x,y,-341,'Tracks',rng.uniform(.7,1.6),rng.randint(0,166))
    log('dunes',len(sand),dunes.get_editor_property('use_continuous_terrain_prototype'))

