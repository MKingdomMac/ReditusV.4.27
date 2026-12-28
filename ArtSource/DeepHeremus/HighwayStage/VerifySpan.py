"""Read-only Unreal 4.27 check for the saved Deep Heremus encounters."""
from pathlib import Path
import json
import unreal as u


def check():
    editor = u.EditorLevelLibrary
    assert editor.get_editor_world().get_name() == 'DeepHeremus'
    actors = {a.get_name(): a for a in editor.get_all_level_actors()}
    span = actors['BP_InteractionBattle2']
    court = actors['DHRoseViaductBattleScene']
    assert span.actor_has_tag('SkyroadStage')
    assert span.get_class() == court.get_class()
    assert span.get_class().get_name() == 'BP_BattleSceneActor_C'
    assert span.get_editor_property('staticCamera')
    assigned = set(json.loads(Path(__file__).with_name('Assigned.json').read_text(encoding='utf8')))
    npcs = {k: a for k, a in actors.items()
            if a.get_class().get_name() in ('EnemyNPC_C', 'BP_ScrapCrewExplorer_C')}
    assert assigned <= set(npcs), assigned - set(npcs)
    for name, actor in npcs.items():
        expected = span if name in assigned else court
        assert actor.get_editor_property('battle') == expected, name

    for key in ['playerSpawnLocations', 'enemySpawnLocations']:
        markers = span.get_editor_property(key)
        originals = court.get_editor_property(key)
        assert len(markers) == len(originals) == 4
        for marker, original in zip(markers, originals):
            assert marker and original and marker != original
            local = span.get_actor_transform().inverse_transform_location(marker.get_actor_location())
            expected = court.get_actor_transform().inverse_transform_location(original.get_actor_location())
            assert all(abs(a-b) < .1 for a,b in zip(local.to_tuple(), expected.to_tuple())), key

    weather = [actor for actor in actors.values() if actor.actor_has_tag('SpanWeather')]
    assert len(weather) == 1, 'Expected one Last Span sandstorm'
    storm = weather[0]
    assert storm.actor_has_tag('DHLastSpan')
    cloud = storm.static_mesh_component
    assert cloud.static_mesh.get_name() == 'SM_SandStormPlane'
    assert cloud.get_material(0).get_name() == 'MI_DH_SpanSand'
    assert not cloud.get_editor_property('cast_shadow')
    assert not cloud.get_editor_property('generate_overlap_events')
    # The material is one-sided. Keep the camera, spawns and suspension line on its visible side.
    facing = storm.get_actor_up_vector()
    foreground = [span.get_editor_property('staticCamera'), actors['DHSeveredsuspensionline']]
    for field in ['playerSpawnLocations', 'enemySpawnLocations']:
        foreground.extend(span.get_editor_property(field))
    for actor in foreground:
        direction = actor.get_actor_location() - storm.get_actor_location()
        assert sum(a*b for a,b in zip(facing.to_tuple(), direction.to_tuple())) > 0, actor.get_name()

    pieces = {name: 0 for name in ('SM_DH_LastSpan', 'SM_DH_SplitPylons')}
    for a in actors.values():
        if not a.actor_has_tag('DHLastSpan'):
            continue
        if isinstance(a, u.PostProcessVolume):
            assert not a.get_editor_property('unbound')
        if isinstance(a, u.StaticMeshActor):
            comp = a.static_mesh_component
            assert str(comp.get_collision_profile_name()) == 'NoCollision'
            assert comp.static_mesh and comp.get_material(0), a.get_name()
            mesh = comp.static_mesh.get_name()
            if mesh in pieces:
                pieces[mesh] += 1
                assert comp.get_material(0).get_name() == 'M_DH_Dustway'
    assert all(v == 1 for v in pieces.values()), pieces
    u.log('ROAD verified {} highway, {} town, 8 spawn markers, sandstorm and both highway meshes'.format(
        len(assigned), len(npcs) - len(assigned)))


if __name__ == '__main__':
    check()
