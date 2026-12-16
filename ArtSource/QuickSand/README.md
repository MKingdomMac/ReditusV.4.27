# QuickSand | The lost cableway

Open `/Game/maps/QuickSand` and expand **QuickSand → Cableway** in the World Outliner. Filter for `QS |` to see only this set.

Two toppled winding towers mark the abandoned line across the sand. The south tower leans into the first span. The north wheel has sunk further into the far bank. Four pale glass lanterns mark landings. Torn flags and the earthbound drums are remnants of the line. The flags are scenery and never indicate a jump or an interaction.

The five folders run from South landing through Buried span, Old relay and Neo V rescue to North landing. Moving a machine actor moves its attached character blocker with it. The marker post has a narrow base so players can pass under the fabric. The loose end of the winch cable has no collision. The existing shale and plant meshes come from `/Game/Art/Heremus/WestWorks/Refit` and have no collision here.

The rescue bank surrounds the second save point. Keep the inner 560 cm clear for Neo V’s rescue. Airloft’s waypoint puzzle comes first. Once the party has set the waypoints and returned, approach the marker and use T or gamepad Y.

## Editing the kit

- `/Game/Art/QuickSand` holds four static meshes, one lit material and one 256 × 256 atlas with nearest filtering. UV0 carries the pixel art and UV1 is for lightmaps.
- `Cableway.blend` contains the four models, a packed texture and a studio preview scene. The FBX files each have their pivot at the intended sand line. The buried parts extend below zero.
- `Cableway.py` regenerates the atlas, FBXs, Blender file and preview beside the script with Blender 5.2 in background mode. Run it in a working copy to keep hand edits.
- `Cableway.png` is a studio render. In the map the pieces use the existing lighting and camera.

