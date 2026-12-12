"""Repair unreachable authored patrol corners in QuickSand using its saved navmesh.

Run in the UE 4.27 editor after saving current work. Healthy patrols, stationary
anchors, actor transforms, AI Blueprints and level geometry are left as authored.
PathPoints remains the normal editable Blueprint array.
"""

import datetime
import json
import math
import pathlib
import shutil

import unreal

LEVEL = "/Game/maps/QuickSand"
SEARCH_RADIUS = 300.0
SEARCH_STEP = 50
PROJECTION_HEIGHT = 650.0
MAX_CORNER_SHIFT = 1000.0


def vector(value):
    return [value.x, value.y, value.z]


def repair():
    if unreal.EditorLevelLibrary.get_game_world():
        raise RuntimeError("Stop Play before repairing the patrol paths.")
    dirty = list(unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages())
    dirty += list(unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages())
    dirty = [p.get_path_name() for p in dirty if not p.get_path_name().startswith("/Temp/")]
    if dirty:
        raise RuntimeError("Save current work before patrol repair: " + ", ".join(dirty))
    if not unreal.EditorLevelLibrary.load_level(LEVEL):
        raise RuntimeError("Could not load QuickSand; no paths changed.")
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not unreal.NavigationSystemV1.get_navigation_system(world):
        raise RuntimeError("QuickSand has no navigation system; no paths changed.")

    def complete(start, end, agent):
        path = unreal.NavigationSystemV1.find_path_to_location_synchronously(world, start, end, agent)
        return path if path and path.is_valid() and not path.is_partial() else None

    def project(point):
        return unreal.NavigationSystemV1.project_point_to_navigation(
            world, point, None, None, unreal.Vector(35, 35, PROJECTION_HEIGHT))

    def all_reachable(start, points, agent):
        segments = list(zip([start] + points[:-1], points))
        if len(points) > 1:
            segments.append((points[-1], points[0]))
        return all(complete(a, b, agent) for a, b in segments)

    pending = []
    checked = []
    seen = set()
    for enemy in unreal.EditorLevelLibrary.get_all_level_actors():
        if enemy.get_class().get_name() != "EnemyNPC_C":
            continue
        patrol = enemy.get_editor_property("PatrolPath")
        if not patrol or patrol.get_path_name() in seen:
            continue
        seen.add(patrol.get_path_name())
        old_local = list(patrol.get_editor_property("PathPoints"))
        if not old_local:
            raise RuntimeError("Empty authored patrol: " + patrol.get_name())
        transform = patrol.get_actor_transform()
        points = [unreal.MathLibrary.transform_location(transform, p) for p in old_local]
        start = enemy.get_actor_location()
        capsule = enemy.get_component_by_class(unreal.CapsuleComponent)
        if capsule:
            start.z -= capsule.get_scaled_capsule_half_height()
        if all_reachable(start, points, enemy):
            checked.append({"patrol": patrol.get_name(), "changed": False})
            continue
        if len(points) == 1:
            raise RuntimeError("Stationary patrol needs placement review: " + patrol.get_name())

        fixed = []
        for index, point in enumerate(points):
            previous = fixed[-1] if fixed else start
            candidates = []
            radius = int(SEARCH_RADIUS)
            for dx in range(-radius, radius + 1, SEARCH_STEP):
                for dy in range(-radius, radius + 1, SEARCH_STEP):
                    if dx * dx + dy * dy > SEARCH_RADIUS ** 2:
                        continue
                    for height in (previous.z, start.z, point.z):
                        candidate = project(unreal.Vector(point.x + dx, point.y + dy, height))
                        if not candidate or not complete(previous, candidate, enemy):
                            continue
                        if index == len(points) - 1 and not complete(candidate, fixed[0], enemy):
                            continue
                        distance = (candidate.x - point.x) ** 2 + (candidate.y - point.y) ** 2
                        if distance <= SEARCH_RADIUS ** 2:
                            candidates.append(((distance, abs(candidate.z - previous.z)), candidate))
            # Keep a disconnected closing corner on the reachable return route;
            # do not bridge islands or change collision to force a path.
            if not candidates and index == len(points) - 1:
                loop = complete(previous, fixed[0], enemy)
                if loop:
                    route = list(loop.get_editor_property("PathPoints"))
                    for a, b in zip(route, route[1:]):
                        dx, dy, dz = b.x - a.x, b.y - a.y, b.z - a.z
                        length = dx * dx + dy * dy + dz * dz
                        t = max(0, min(1, ((point.x-a.x)*dx + (point.y-a.y)*dy + (point.z-a.z)*dz) / length)) if length else 0
                        candidate = project(unreal.Vector(a.x+t*dx, a.y+t*dy, a.z+t*dz))
                        if candidate and complete(previous, candidate, enemy) and complete(candidate, fixed[0], enemy):
                            distance = (candidate.x-point.x)**2 + (candidate.y-point.y)**2
                            candidates.append(((distance, abs(candidate.z-previous.z)), candidate))
            if not candidates:
                raise RuntimeError("No reachable corner for " + patrol.get_name() + " point " + str(index))
            score, chosen = min(candidates, key=lambda item: item[0])
            if math.sqrt(score[0]) > MAX_CORNER_SHIFT:
                raise RuntimeError("Required corner shift exceeds limit for " + patrol.get_name())
            fixed.append(chosen)
        if not all_reachable(start, fixed, enemy):
            raise RuntimeError("Repaired loop is incomplete: " + patrol.get_name())
        new_local = [unreal.MathLibrary.inverse_transform_location(transform, p) for p in fixed]
        details = {"patrol": patrol.get_name(), "changed": True,
                   "before_local": [vector(p) for p in old_local],
                   "after_local": [vector(p) for p in new_local],
                   "horizontal_shifts": [math.hypot(a.x-b.x, a.y-b.y) for a,b in zip(points, fixed)]}
        checked.append(details)
        pending.append((patrol, new_local))

    root = pathlib.Path(unreal.Paths.project_dir()).resolve()
    output = root / "Saved/ReditusBlueprintRepair/QuicksandPatrols" / datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    output.mkdir(parents=True, exist_ok=True)
    if pending:
        shutil.copy2(root / "Content/maps/QuickSand.umap", output / "QuickSand_before.umap")
        for patrol, points in pending:
            patrol.modify()
            patrol.set_editor_property("PathPoints", points)
        if not unreal.EditorLevelLibrary.save_current_level():
            raise RuntimeError("Could not save patrol repair; backup: " + str(output))
    (output / "result.json").write_text(json.dumps({"level": LEVEL, "patrols": checked,
        "saved": bool(pending), "complete_loops": True}, indent=2))
    unreal.log("REDITUS_QUICKSAND_PATROLS: checked %d, repaired and saved %d; report %s" % (len(checked), len(pending), output))


repair()
