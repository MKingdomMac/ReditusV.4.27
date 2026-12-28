# DeepHeremus observatory

The reception room is in the persistent DeepHeremus map. Find **DH | Observatory | Reception** in the World Outliner under **Deep Heremus / Observatory**. The front steps are at X 10029, Y -9540. Walk north up the steps. The open drawer is on the right.

The room shares the original entrance volume, observatory shell and Airloft quest site. The native actor in [ReditusObservatory.cpp](../../../Source/Chapter1Reditus/Overworld/ReditusObservatory.cpp) checks the local pawn against the trigger, including when a save loads inside. The camera keeps its usual follow behavior, spring arm length and field of view. The floor and furniture supply the collision while the original shell supplies the outside view.

Inside, the scene tint fades to white so the glass keeps its blue highlights. Stencil value 233 keeps the room clear when the surrounding town dims. Stencil 232 marks the foundation and steps for a depth check where they meet the sand.

The search interaction and glint are the original CampWestLodgings and CampSearchWestLodgings objects. Their shared quest **A Fire for the Night** uses the saved event ID `Ruins_WestLodgings`. The desk prompt appears while the search is available. The original quest handles the reward and suppresses the glint after collection.

## Play check

1. Approach from the south and walk up the center of the steps. The facade opens at the doorway and the town fades behind the [reception room](Reception-in-game.png).
2. Walk back down and re-enter. The exterior should return between visits. In the gameplay test Airloft kept a 90° field of view and a camera distance of 800 Unreal units throughout.
3. With the quest active and the site uncollected, approach the [drawer below the green lamp](Desk-search.png). Search once. The sparkle disappears and the same site cannot grant a second find.

## Artwork

- [Observatory.blend](Observatory.blend) contains the four registered mesh parts. All share the landing pivot at (10068, -9804, 768) in Unreal. The Blender file uses the Preview color attribute for the paint swatches.
- [BuildObservatory.py](BuildObservatory.py) regenerates the scene, FBXs and convex collision with Blender 4.5 in background mode. UV0 is the surface projection. UV1 and UV2 supply the paint and glow.
- [Interior.ush](Interior.ush) shades the materials on a pixel grid. The light through the broken dome, contact shadows and desk lamp are authored in room coordinates. Update the origin in the shader if relocating the whole room. [Surround.ush](Surround.ush) dims and softens the town during entry.
- [ImportObservatory.py](ImportObservatory.py) imports the FBXs and embeds the shader code in two Unreal materials. [PlaceObservatory.py](PlaceObservatory.py) exposes placement and reference checks for a staging copy with DeepHeremus loaded. The level already contains these changes.
- [Concept art](../../../ConceptArt/DeepHeremus/Observatory/Airloft-Reception-Cutaway.png)

