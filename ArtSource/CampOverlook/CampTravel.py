"""Restore the walk-through doors after building the V2 camp. Run with the three maps closed."""
import unreal as u

E = u.EditorLevelLibrary
CAMP = 'RediitCampV2'
# Use the game's own overlap -> ChangeMap -> ChoosePlayerStart path. The
# same ID is shared by the destination's start and the departing door.
routes = {
    'Tower': [
        ('skinneydooreastwest_2', CAMP, 'OutsideTower'),
        ('skinnydoornorth_2', CAMP, 'TortureRoom'),
    ],
    'Heremus': [('skinnydoornorth2_2', CAMP, 'CampSouth')],
    CAMP: [
        ('skinneydooreastwest_2', 'Tower', 'OutsideTower'),
        ('skinnydoornorth_2', 'Tower', 'TortureRoom'),
        ('skinnydoornorth2_2', 'Heremus', 'Camp'),
    ],
}
def check_start(actors, tag):
    starts = [a for a in actors.values() if isinstance(a,u.PlayerStart)
              and str(a.get_editor_property('player_start_tag')) == tag]
    assert len(starts) == 1, (tag, len(starts))
    return starts[0]

def build_south_gate():
    """Reimport the gate and tower kits on the existing V2 map."""
    import runpy
    from pathlib import Path
    kit=runpy.run_path(str(Path(__file__).with_name('Import.py')))
    kit['court_maps']('SouthGate',512)
    kit['court_material'](sheet='SouthGate')
    kit['import_kit']('CourtGeometry.json',True,only={'GreatTower'})
    kit['import_kit']('SouthGateGeometry.json',True)
    kit['import_kit']('GreatTowerGeometry.json',True,only={'GreatScaffold'})
    actors=update(CAMP,save=False)
    place_south_gate(actors)
    assert E.save_current_level()

def place_mesh(actors,key,title,count,pos,folder):
    root='/Game/CampOverlook/Art/SM_RC2_'
    labels={a.get_actor_label():a for a in actors.values()}
    mesh=u.EditorAssetLibrary.load_asset(root+key)
    assert mesh and u.EditorStaticMeshLibrary.get_convex_collision_count(mesh)==count
    name='RC | '+title
    actor=labels.get(name)
    if not actor and key=='TowerWorks':
        actor=labels.get('RC | Unfinished tower wing')
    if not actor and key=='RoofEntry':
        actor=labels.get('RC | Roof stair entrance')
    if not actor:
        # The camp commandlet has no editor viewport for the actor factory.
        if hasattr(u,'SilkBuilder'):
            actor=u.SilkBuilder.place(E.get_editor_world(),u.StaticMeshActor,pos,u.Rotator())
        else:
            actor=E.spawn_actor_from_object(mesh,pos)
    actor.modify()
    actor.set_actor_label(name)
    actor.set_folder_path(folder)
    actor.set_actor_location(pos,False,True)
    part=actor.static_mesh_component
    part.modify()
    part.set_editor_property('static_mesh',mesh)
    part.set_collision_profile_name('BlockAll')
    part.set_collision_response_to_channel(u.CollisionChannel.ECC_CAMERA,u.CollisionResponseType.ECR_IGNORE)
    part.set_cast_shadow(True)
    actor.set_actor_enable_collision(True)
    u.log('OBSERV placed {} {}'.format(name,actor.get_actor_bounds(False)))
    actors[actor.get_name()]=actor

# Three finds on separate upper pillars. Retain the old gold cache by the tower foot.
UPPER_CHESTS = {
    'Legacy_BP_Chest7_2': (1461,-1442,234),
    'Legacy_BP_Chest11': (1480,-1825,1739),
    'Legacy_BP_Chest2_2': (1480,-2134,1776),
    'Legacy_BP_ChestLocked2_2': (1807,-2134,1755),
}

def place_roof(actors):
    deck, = [a for a in actors.values() if a.actor_has_tag('RC_GreatScaffold')]
    origin = deck.get_actor_location()
    assert (round(origin.x),round(origin.y),round(origin.z)) == (1650,-1583,200)
    for key,title,count in [('RoofEntry','Open timber stairwell',4),('TowerWorks','Unfinished tower crown',27)]:
        place_mesh(actors,key,title,count,origin,'Overlook/Tower')
    for name,actor in actors.items():
        if name.startswith('apocalypse_Building') and actor.get_actor_location().z>3000:
            actor.modify()
            actor.set_editor_property('tags',list(dict.fromkeys([str(t) for t in actor.tags]+['RC_FlashbackBuilding'])))
    # Only the last steps reach this overlap. Neither the deck nor the
    # lateral approaches to the chests share its vertical interval.
    door=actors['skinnydoornorth_2']
    door.modify()
    door.set_actor_location(origin+u.Vector(-10,-500,1185),False,True)
    # The blueprint's box is rotated 90 degrees under its root. Size it
    # across both rails and validate the world bounds, including that turn.
    door.set_actor_scale3d(u.Vector(.228,55,1.2))
    # Come back on the level planks at the head of the flight.
    landing=check_start(actors,'TortureRoom')
    landing.modify()
    landing.set_actor_location(origin+u.Vector(-10,-122,1380),False,True)
    center,extent=door.get_actor_bounds(True)
    assert center.z+extent.z<origin.z+1304-48
    assert 62<extent.x<76 and 19<extent.y<31
    assert abs(landing.get_actor_location().y-center.y)>extent.y+48
    for key,pos in UPPER_CHESTS.items():
        chest,=[a for a in actors.values() if a.actor_has_tag(key)]
        assert chest.get_class().get_name() in ('BP_Chest_C','BP_ChestLocked_C')
        chest.modify()
        chest.set_actor_location(u.Vector(*pos),False,True)
        u.log('OBSERV tower loot {} {}'.format(key,chest.get_actor_location()))

def place_south_gate(actors):
    pos=u.Vector(0,4240,0)
    labels={a.get_actor_label():a for a in actors.values()}
    for key,title in [('SouthGate','South gate'),('SouthWestStakes','West stockade'),('SouthEastStakes','East stockade')]:
        place_mesh(actors,key,title,6,pos,'Overlook/Trail')
    place_roof(actors)
    # Keep the original finds and their item IDs on the playable side.
    for i,x,y in [(63,-3340,4310),(65,-1450,4280),(67,-736,4020),(70,2250,4290)]:
        find=labels['RC | Exposed root '+str(i)]
        find.modify()
        find.set_actor_location(u.Vector(x,y,23),False,True)
    # Keep the default start one clear capsule away from the Heremus arrival.
    start=check_start(actors,'Camp')
    start.modify()
    start.set_actor_location(u.Vector(100,4240,90),False,True)
    start.set_actor_rotation(u.Rotator(0,0,0),True)

def update(level, save=True):
    assert E.load_level('/Game/maps/' + level)
    actors = {a.get_name(): a for a in E.get_all_level_actors()}
    # UE may also change the internal name when the label is first set.
    if level == CAMP and 'skinneydooreastwest_2' not in actors:
        gate, = [a for a in actors.values() if a.get_actor_label() == 'RC | Great Tower entrance']
        actors['skinneydooreastwest_2'] = gate
    if level == 'Tower' and save:
        # The side stair sits behind the near wall from the gameplay camera.
        # Arrive at its foot, clear of the wall and the hanging cage.
        landing = check_start(actors,'TortureRoom')
        landing.modify()
        landing.set_actor_location(u.Vector(28540,-11565,1240),False,True)
    if level == CAMP and save:
        # The door mesh's collision extends ~114 units out from the facade.
        # Put the overlap on the walkable side, within the two door jambs.
        gate = actors['skinneydooreastwest_2']
        gate.modify()
        gate.set_actor_location(u.Vector(1650,-1450,273),False,True)
        gate.set_actor_scale3d(u.Vector(.78,10,2.35))
        gate.set_actor_label('RC | Great Tower entrance')
        # The shared quest data holds V1 world coordinates. Put the V2
        # playback markers on the path in front of its relocated forge.
        for key in ('CraftTutorial', 'CraftTutorial2'):
            lesson = actors[key]
            tags = list(lesson.get_editor_property('tags'))
            assert u.Name(key) in tags
            lesson.modify()
            lesson.set_actor_location(u.Vector(2325,821,80),False,True)
            if u.Name('RC_ForgeArrival') not in tags:
                lesson.set_editor_property('tags',tags + [u.Name('RC_ForgeArrival')])
            assert abs(lesson.get_actor_location().x - 2325) < 1
        # Just like V1, spawn BETWEEN the story threshold (4120) and the
        # map exit (4360). The first walk north must run the homecoming.
        # Later arrivals are clear of both overlaps.
        arrivals = [a for a in actors.values() if isinstance(a,u.PlayerStart)
                    and str(a.get_editor_property('player_start_tag')) == 'CampSouth']
        assert len(arrivals) <= 1
        arrival = arrivals[0] if arrivals else E.spawn_actor_from_class(u.PlayerStart,u.Vector(0,4240,90))
        arrival.modify()
        arrival.set_actor_label('RC | Arrival from Heremus')
        arrival.set_actor_location(u.Vector(0,4240,90),False,True)
        arrival.set_actor_rotation(u.Rotator(0,0,0),True)
        arrival.set_editor_property('player_start_tag',u.Name('CampSouth'))
        actors[arrival.get_name()] = arrival
        if u.EditorAssetLibrary.does_asset_exist('/Game/CampOverlook/Art/SM_RC2_SouthGate'):
            place_south_gate(actors)
    for name, dest, tag in routes[level]:
        door = actors[name]
        assert door.get_class().get_name() in ('BP_Skinnydoornorth_C','BP_skinneydooreastwest_C')
        assert str(door.get_editor_property('WhereTo?')) in (dest,'RediitCamp')
        assert str(door.get_editor_property('door ID')) in (tag,'Camp')
        if save:
            door.modify()
            door.set_editor_property('WhereTo?',u.Name(dest))
            door.set_editor_property('door ID',u.Name(tag))
        assert str(door.get_editor_property('WhereTo?')) == dest
        assert str(door.get_editor_property('door ID')) == tag
        box = door.get_component_by_class(u.BoxComponent)
        assert door.get_actor_enable_collision() and box.get_editor_property('generate_overlap_events')
        assert box.get_collision_enabled() != u.CollisionEnabled.NO_COLLISION
        u.log('OBSERV door {} {} -> {} {} at {}'.format(level,name,dest,tag,door.get_actor_location()))
    for exits in routes.values():
        for _,dest,tag in exits:
            if dest == level:
                check_start(actors,tag)
    if level == CAMP:
        assert actors['TriggerVolume32_3'].get_actor_enable_collision()
        start = check_start(actors,'CampSouth')
        y = start.get_actor_location().y
        assert abs(start.get_actor_rotation().yaw) < 1
        for key, direction in [('TriggerVolume32_3', 1), ('skinnydoornorth2_2', -1)]:
            center, extent = actors[key].get_actor_bounds(False)
            assert (y - center.y) * direction > extent.y + 34, key
        assert check_start(actors,'Camp').get_name() == 'PlayerStart_1'
    if save:
        assert E.save_current_level()
    return actors

if __name__ == '__main__':
    for level in routes:
        update(level)

