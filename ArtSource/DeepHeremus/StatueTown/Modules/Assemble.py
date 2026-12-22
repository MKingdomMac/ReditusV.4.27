"""Statue Square modular buildings for UE 4.27. Import with runpy, then call spawn().
This module never saves a level. A caller can also fit an existing static mesh actor.
"""
import json
from pathlib import Path
import unreal as u
from math import isclose

E = u.EditorLevelLibrary
V = u.Vector
base = '/Game/Art/DeepHeremus/StatueTown/Modules/'
kit = json.loads(Path(__file__).with_name('Modules.json').read_text())
recipes = kit['buildings']

def mesh(tag):
    path = base + 'SM_DH_Kit_' + tag
    result = u.load_object(None, path + '.' + path.split('/')[-1])
    assert result, path
    return result

def configure(actor, tag):
    component = actor.static_mesh_component
    obj = mesh(tag)
    actor.modify()
    component.modify()
    if component.static_mesh != obj:
        component.set_static_mesh(obj)
    # Let each part display its own material after a manual swap in Details.
    component.set_material(0, None)
    assert component.get_material(0) == obj.get_material(0)
    if kit['meshes'][tag][1]:
        component.set_collision_profile_name('BlockAll')
        camera = u.CollisionChannel.ECC_CAMERA
        response = type(component.get_collision_response_to_channel(camera))
        ignore = next(getattr(response,k) for k in dir(response) if k.endswith('IGNORE'))
        component.set_collision_response_to_channel(camera, ignore)
        component.set_editor_property('can_character_step_up_on', u.CanBeCharacterBase.ECB_NO)
    else:
        component.set_collision_profile_name('NoCollision')
    component.set_editor_property('generate_overlap_events',False)

def spawn(recipe, location=None, yaw=0, name=None, parent=None, created=None):
    """Spawn a kit at native size, or refit an existing base to its original footprint."""
    assert recipe in recipes and not E.get_game_world()
    spec = recipes[recipe]
    tag, _ = spec['pieces'][0]
    if parent is None:
        assert location is not None
        position = V(*location)
        rotation = u.Rotator(0,0,yaw)
        parent = E.spawn_actor_from_object(mesh(tag),position,rotation)
        if created is not None:
            created.append(parent)
        parent.set_actor_location_and_rotation(position,rotation,False,True)
        parent.set_actor_label(name or recipe)
        parent.set_actor_scale3d(V(1,1,1))
    else:
        assert isinstance(parent,u.StaticMeshActor)
        parent.modify()
        scale = parent.get_actor_scale3d().to_tuple()
        parent.set_actor_scale3d(V(*(x*y for x,y in zip(scale, spec['scale']))))
    configure(parent,tag)
    rule = u.AttachmentRule.KEEP_WORLD
    for tag, z in spec['pieces'][1:]:
        # Setting the relative transform explicitly also handles tilted market stalls.
        actor = E.spawn_actor_from_object(mesh(tag),parent.get_actor_location(),parent.get_actor_rotation())
        if created is not None:
            created.append(actor)
        actor.set_actor_label(parent.get_actor_label()+' / '+tag.replace('_',' '))
        actor.set_folder_path(parent.get_folder_path())
        configure(actor,tag)
        actor.attach_to_actor(parent,'',rule,rule,rule,False)
        assert actor.get_attach_parent_actor() == parent
        actor.set_actor_relative_location(V(0,0,z),False,True)
        actor.set_actor_relative_rotation(u.Rotator(0,0,0),False,True)
        actor.set_actor_relative_scale3d(V(1,1,1))
    return parent

def check(parent, recipe):
    parts = recipes[recipe]['pieces']
    children = list(parent.get_attached_actors())
    assert len(children)==len(parts)-1, (recipe, len(children))
    # get_attached_actors() order is unspecified. Return actors in recipe order.
    ordered = []
    for i,(tag,z) in enumerate(parts):
        obj = mesh(tag)
        a = parent
        if i:
            a = next(c for c in children if c.static_mesh_component.static_mesh == obj
                     and isclose(c.static_mesh_component.get_editor_property('relative_location').z,z,abs_tol=.005))
            children.remove(a)
        ordered.append(a)
        comp = a.static_mesh_component
        assert comp.static_mesh==obj and comp.get_material(0)==obj.get_material(0),tag
        if i:
            for key,goal in [('relative_location',(0,0,z)),('relative_rotation',(0,0,0)),('relative_scale3d',(1,1,1))]:
                actual=comp.get_editor_property(key).to_tuple()
                assert all(isclose(x,y,abs_tol=.005) for x,y in zip(actual,goal)),(recipe,tag,key,actual)
        if kit['meshes'][tag][1]:
            assert comp.get_collision_response_to_channel(u.CollisionChannel.ECC_CAMERA).name.endswith('IGNORE'),tag
            assert comp.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN).name.endswith('BLOCK'),tag
        else:
            assert str(comp.get_collision_profile_name())=='NoCollision',tag
    return ordered

