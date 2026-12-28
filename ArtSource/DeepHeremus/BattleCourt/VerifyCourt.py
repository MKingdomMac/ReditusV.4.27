"""Read-only checks in the currently open DeepHeremus level."""
import runpy
from pathlib import Path
import unreal as u

def check():
    spec=runpy.run_path(str(Path(__file__).with_name('PlaceCourt.py')))
    editor=u.EditorLevelLibrary
    assert editor.get_editor_world().get_name()=='DeepHeremus'
    actors={a.get_name():a for a in editor.get_all_level_actors()}
    stage=[a for a in actors.values() if a.actor_has_tag('DHRoseCourt')]
    scene,=[a for a in stage if a.get_class().get_name()=='BP_BattleSceneActor_C']
    assert scene.get_editor_property('staticCamera')
    highway=actors['BP_InteractionBattle2']
    for actor in spec['sites']:
        # The yard lookout now shares the Last Span scene with the riders.
        use_highway=actor=='EnemyNPC1_2' and highway.actor_has_tag('SkyroadStage')
        assert actors[actor].get_editor_property('battle')==(highway if use_highway else scene),actor
    # Check the factory positions in local coordinates. The entire actor can move.
    groups={'playerSpawnLocations':[(503,480,-5),(483,353,-5),(451,223,-5),(434,61,-5)],
            'enemySpawnLocations':[(-479,444,-5),(-408,343,0),(-343,243,-5),(-254,150,-5)]}
    for key,locations in groups.items():
        markers=scene.get_editor_property(key)
        assert len(markers)==len(locations)
        for marker,xyz in zip(markers,locations):
            # The parent construction script scales the root by the interaction
            # radius. The eight prebuilt markers already include that scale.
            v=scene.get_actor_transform().inverse_transform_location(marker.get_actor_location())
            local=[x*y for x,y in zip(v.to_tuple(),scene.get_actor_scale3d().to_tuple())]
            assert all(abs(x-y)<.1 for x,y in zip(local,xyz)),(key,xyz,local)
    count={m:0 for m in spec['pieces']}
    for obj in stage:
        if isinstance(obj,u.StaticMeshActor):
            comp=obj.static_mesh_component
            assert str(comp.get_collision_profile_name())=='NoCollision',obj.get_name()
            assert comp.static_mesh and comp.get_material(0),obj.get_name()
            for name in count:
                if comp.static_mesh.get_name()=='SM_DH_'+name:
                    assert comp.get_material(0).get_name()=='M_DH_StatueSquare'
                    count[name]+=1
        if isinstance(obj,u.PostProcessVolume):
            assert not obj.get_editor_property('unbound')
    assert count==dict(CourtPaving=1,CourtPortico=1,CourtViaduct=2),count
    assert 'BP_InteractionBattle2' in actors
    u.log('COURT verified scene, eight markers, five encounters and '+str(len(stage))+' tagged actors')
if __name__=='__main__':check()
