# Rediit Camp V2

Open `/Game/maps/RediitCampV2` in the editor. The Heremus and Tower entrances now lead to V2. See [travel and Mount Up](../CampOverlook/README.md#travel-and-mount-up) for the current routes and departure choices. The camp journal mode travels with the save.

## Finding the new work

- In the World Outliner, search for `RC |`. The Trade roads and Low terrace walls actors in **Camp V2 / Tile Map** use 100 cm cells. Their terrain is editable with the project's tile map editor.
- The High Priest's original house stays at street level. Its entrance and return door use the existing door Blueprint. Search for `RC | High Priest - return` and press F to frame the interior, 30,000 cm above the old rooms. The two door destinations on each actor point to the opposite side. This keeps repeated visits consistent with the original door's alternating outputs.
- The original upstairs trigger still handles the floor above the stairs. The exterior stays in place throughout. The house and tent view settings live in `Source/Chapter1Reditus/UI/RediitRoomView.h`. The new exterior door logic, three story arrival points and interior transform tracks are saved in the V2 map and its copied sequences. If you move the whole room, move those points and tracks with it.
- `/Game/CampV2/Cinematics` contains the sequence copies for this map. Dialogue assets are shared with the original camp. Editing a shared dialogue changes both.
- `/Game/CampV2/Scenery` contains the new modular meshes and local materials. Run BuildCamp.py and BuildChapel.py from Blender in background mode to reproduce the FBX files here. Both scripts write beside themselves. They don't edit the Unreal map.

## Mount Up

The ten supplies appear under the existing Mount Up quest. Individual hand-in records protect the item grants and NPC dialogue conditions. The original side-quest row of Mount Up is the one used by the departure check. The separate MainQuests row with the same display name is unrelated to this check. Optional quests remain available.

## Story checks before release

Play the whole introduction, enter and leave both story tents, follow the High Priest upstairs, test both responses to Theresa, complete recruitment and return to the gate. Check one save and reload halfway through the supplies. The original sequences include unresolved scenery references. A binding comparison only checks that previously working references were retained.
