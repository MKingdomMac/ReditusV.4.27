"""Run from File > Execute Python Script with Silk Hollow open. No load or save."""
from collections import Counter
import unreal as u

FLOOR_TOLERANCE_CM = 2


def check_webs():
    world = u.EditorLevelLibrary.get_editor_world()
    if not world or world.get_name() != 'SilkHollow':
        raise RuntimeError('Open SilkHollow in the level editor before checking its webs.')
    actors = u.EditorLevelLibrary.get_all_level_actors()
    # Labels are editable and can be repeated. Inspect each actor independently.
    traps = [a for a in actors if isinstance(a, u.ReditusWebTrap)]
    spiders = [a for a in actors if a.actor_has_tag('SilkSpider')]
    silk = u.EditorAssetLibrary.load_asset('/Game/Art/DeepHeremus/SilkHollow/M_DH_WebSilk')
    materials, problems = Counter(), []

    def grounded(point):
        z = point.z
        hit = u.SystemLibrary.line_trace_single(
            world, u.Vector(point.x, point.y, z+100), u.Vector(point.x, point.y, z-80),
            u.TraceTypeQuery.TRACE_TYPE_QUERY1, False, spiders, u.DrawDebugTrace.NONE, True)
        if not hit:
            return False
        result = hit.to_tuple()
        return (result[9] and result[9].get_actor_label() == 'SH | Silk_Floor'
                and abs(result[5].z-z) < FLOOR_TOLERANCE_CM)

    for trap in traps:
        label = '{} ({})'.format(trap.get_actor_label(), trap.get_name())
        def issue(reason):
            problems.append(label + ' — ' + reason)

        prop = trap.get_editor_property
        if not grounded(trap.get_actor_location()):
            issue('Place the foot of the web on the cave floor.')
        if not 1 <= prop('presses_to_escape') <= 50:
            issue('Set Presses to Escape between 1 and 50.')
        if not prop('status_table') or prop('status_table').get_name() != 'DT_Buffs':
            issue('Set Status Table to DT_Buffs.')
        if not prop('left_tie').x < 0 < prop('right_tie').x:
            issue('Place the ties on opposite sides of the web.')
        if trap.get_components_by_class(u.PaperSpriteComponent) or trap.get_components_by_class(u.StaticMeshComponent):
            issue('Remove the old web sprite or static mesh.')
        mat = prop('silk_material')
        parent = mat
        while isinstance(parent, u.MaterialInstanceConstant):
            parent = parent.get_editor_property('parent')
        if not silk or parent != silk:
            issue('Assign a Silk Material based on M_DH_WebSilk.')
        else:
            materials[mat.get_name()] += 1
        web = trap.get_component_by_class(u.ProceduralMeshComponent)
        if not web or web.get_num_sections() != 1 or web.get_material(0) != mat:
            issue('Use Spin Web to rebuild the strands with the selected material.')
        elif web.get_collision_enabled() != u.CollisionEnabled.NO_COLLISION:
            issue('Disable collision on the Filaments component.')

    if not traps:
        problems.append('No ReditusWebTrap actors found in Silk Hollow.')
    if problems:
        raise RuntimeError('Silk Hollow web checks failed\n' + '\n'.join(problems))
    u.log('SILK verified {} grounded silk traps'.format(len(traps)))
    u.log('SILK material instance counts '+str(dict(materials)))
    return traps


webs = check_webs()
