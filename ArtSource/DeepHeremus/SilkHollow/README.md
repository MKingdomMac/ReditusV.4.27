# Silk Hollow

The entrance is in Deep Heremus above the broken bridge. In the Outliner, select **SH | Silk Hollow entrance** in **Silk Hollow / Collapse**. The centre is at (15241, −15008, 1766). The clear lane passes on the east side. The two webbed Rediits and the loose strands are in **Silk Hollow / Clues**.

## Editing the fall

* The centre of the walk trigger has a 76 cm radius. An ordinary grounded party leader can set it off. The cutaway uses the Mountain tile map and the Cube underneath it. If you move it, update the 4 × 4 tile coordinates, rim, guide and fragments together.
* Edit **LS_SilkCollapse** with Deep Heremus open. The nine plates have separate transform tracks. The guide's vertical motion drives the current leader. The fixed camera's offset is on the entrance actor. The fall resets when the cavern takes over.
* The trigger streams **/Game/maps/SilkHollow** at (−60000, 0, 0) inside the current world. Edit this map at local coordinates. The landing is (0, −285, 0). Both exits return to (15740, −15360, 1765) on the mountain.
* Return by walking back towards (0, 65, 0), or head to (478, −18520, 0) on the right side of the last chamber. The large spider and captives remain visual markers for the future quest.

## Spider encounters

Select **SH | Aranea** followed by the site name in the Outliner. Change **Table Enemy Spawns** on that NPC to choose rows from **DT_Enemies**. Each of the twelve patrols has a [saved encounter](CaveSpiders/README.md#encounters). The first spider matches the roaming sprite. Keep the legacy enemy class entries empty.

Each NPC uses **SH | Battle Grotto** in **Silk Hollow / Battle Grotto**. The scene is at (9000, −8600, 0) in the standalone map. Press **F** with it selected to frame the set. It has a battle camera and four spawn markers per side. The rocks, lamps, falling sand and decorative silk are scenery. The lighting volume covers the grotto. Play from Deep Heremus to use the game's battle controller.

Each spider follows a nearby **SH | Patrol** path. Edit its four local points and wait time on the path. Adjust patrol speed (200 cm/s), chase speed (250 cm/s) and range (420 cm) on the entrance actor under **Cavern / Spiders**.

The patrols use the Aranea, Ember Skitter and Silkweaver Pixel 2D Blueprints under `MovingEnemyNpc/DeepHeremusEnemyOverworld`. Their flipbooks are in the Spider, EmberSkitter and Silkweaver folders under `/Game/Flipbooks/EnemyNpcFlipbooks/OverWorld/DeepHeremus`. For the Aseprite sources and PaperZD battle animations, see [Cave spiders](CaveSpiders/README.md) and [Spider Boss](SpiderBoss/README.md).

## Spider webs

In **Silk Hollow / Webs**, Alt-drag a whole **SH | Web** actor to add another trap. Each trap works on its own. Select the copy to change **Presses to Escape** (default 12). The strands brighten while the leader is caught. Spiders continue patrolling until they spot the party normally. To make a trap more dangerous, position it within sight of a patrol route. To move the route, edit the points on the **SH | Patrol** actor.

With **SilkHollow** open, choose **File → Execute Python Script…** and select [CheckWebs.py](CheckWebs.py) from this folder. Read **Output Log** for totals or the names of traps that need attention. This checks the open level, including unsaved duplicates, without saving or switching maps. There is no web count to update and no spider assignment is needed.

[VerifyHollow.py](VerifyHollow.py) runs the same checks on the saved map and also checks the patrols, jump clearances and walking routes. [AssembleHollow.py](AssembleHollow.py) keeps existing traps when rebuilding scenery. [PlaceWebs.py](PlaceWebs.py) restores missing named sites and leaves added webs in place.

The web holds the leader while its counter is up. Tap X on the controller, X on the keyboard or Space repeatedly. Breaking free tears the web and clears the danger. It stays torn until the party moves away. Starting combat while trapped applies the Slow row in DT_Buffs to each living active party member for three personal turns. It halves ATB gain, can be refreshed by Webbing and ends with the battle.

Choose **Orb**, **Veil** or **Torn** under **Weave**. Change **Weave Seed** for a different pattern. Drag the **Left Tie** and **Right Tie** widgets onto rocks to anchor the upper strands. **Spin Web** rebuilds the strands at the same location. Keep the trap's foot on a flat tile.

In `/Game/Art/DeepHeremus/SilkHollow`, open **MI_DH_WebSilk_Orb**, **MI_DH_WebSilk_Veil** or **MI_DH_WebSilk_Torn**. In the **Silk** group, check **Thickness**, **Rest Opacity** or **Sheen** to override that setting for all webs using the instance. Uncheck it to inherit the value from **M_DH_WebSilk** again. The parent defaults are 1.0, 0.36 and 0.72 respectively.

**Weave** controls the strand layout. **Silk Material** controls the finish. When switching the weave on an existing trap, select the matching instance there too. To tune one trap separately, duplicate its instance and assign the copy to that trap. PlaceWebs.py preserves existing material overrides and creates missing instances when importing the silk.

The trap sends the bend weight and tension through UV2. It pulls the center toward the player while the outer ties stay in place. The parent graph embeds WebSilk.hlsl. Rebuild it with `silk_material()` in PlaceWebs.py after editing the shader source. This overwrites direct edits to the graph. The old T_DH_Web images are kept for reference.

## Optional passages

East of the Spillway crossing, follow the east wall and turn south up the slope to the first empty alcove. From the fork before Veil, head east and descend to the second. There is room for a chest at local (3120, −6720, 72) and (2880, −12480, −72) respectively. The west gallery connects the approach to Shelf with Burrow around a rock island. Run DrawLayout.py to regenerate the route map after editing the layout.

## Jumping and sandfalls

Warm light marks three running jumps. At Overlook, jump north to bypass the web on the west ledge. At Spillway, the eastward jump saves time, and the southern bend is clear of webs. The Spillway spider guards a patch of silk beyond the crossing, where the passage widens. At Shelf, jump north to avoid the eastern web or take the longer west gallery. The [route map](../../../ConceptArt/DeepHeremus/SilkHollow/Layout.svg) marks the two webbed detours in violet. Keep the foreground rock at (0, 33) low so the camera can see across Spillway.

The route from the landing to the matriarch measures 121 or 123 tiles via the two opening branches, counting the three 240 cm gaps. Run towards the pale stones and jump near the edge. Taking the longer way around all three gaps gives a 129 or 131 tile route. Four other holes have darker copper edges. One shared **SH | Fall recovery** actor below the floor uses BP_DamageOnTouch. The entrance tracks the last patch of safe ground under the current leader and restores the mountain checkpoint on exit.

The twelve **Silk Hollow / Sandfalls** actors share **P_DH_SilkSandfall** in the cavern's art folder. Edit its three grain streams, two soft streaks and floor dust in Cascade. The emitter origin sits at ground level and the grains start about three metres above it. Move the corresponding shelf, sand light and emitter together when changing the room.

## Repainting the cavern

Open **/Game/maps/SilkHollow** and expand **Silk Hollow / Terrain**. Use the existing Tile Map editor on **SH | Silk_Floor** or **SH | Silk_Walls**. Both actors use a 240 cm grid in modular mode. The normal brush, palette and undo tools operate on the saved cells.

Keep **Chunk Size** at 10 on both actors. This limits the bounds of the movable instanced meshes to avoid large pre-shadows while preserving dynamic shadows.

* Earth, Silt, Loam and Scree are alternative 64 × 64 skins. Each of their Aseprite files has clay, grit and shale layers. Earth.lua builds the relief from soil and shale heights. The ORM texture stores occlusion, roughness and metallic in RGB. Packed clay uses a roughness floor of 239 out of 255 and specular 0.035. The PNGs tile in the original orientation. Keep floor yaw at zero to preserve the matching borders.
* The label gives the elevation of a flat or the low edge of a slope. Each slope rises 72 cm towards the named compass direction. North is negative Y. An eastbound climb from the lower passage uses UpEast at −72 cm, then UpEast at 0 cm, then Floor at +72 cm. The current surfaces stay in range of the save restoration trace.
* Lantern caps are nonblocking Paper2D actors under **Silk Hollow / Lantern caps**. Lantern, Honey and Bells have 64 × 64 Aseprite layers for ferns, caps, and moss. M_DH_SilkLanterns reads each sprite's own DirectX normal map from additional texture slot 0. The caps retain their warm color in low light. Caps.lua models the cap, gills and stalk separately so painted highlights stay flat. The bottom centre sits 0.65 cm into the dirt. Keep the same tilt as the other sprites and move the matching Caps light with each lit cluster.
* Walls have a separate grid with its bottom at ground level. Use Lip and Drop on the camera side. Keep the path and wall cells disjoint, update both actors when widening a path, and move the associated webbing, lights and caps with the changed outline.
* The landing, near exit and far exit are at elevation zero. Keep each one clear. The local grading volume is bounded to the cave.

## Source

The runtime modules are ReditusSilkHollow and TileMapRuntime. The new TileMapLayoutLibrary editor utility places a batch of tiles with a single undo step. It is used only when regenerating the layout. Normal painting and playing the saved map work with the existing tile editor.

1. Run Earth.lua and Caps.lua with Aseprite in batch mode with --script-param root=<absolute source folder> before --script to regenerate the original source art. Running the generators again replaces the layered originals. To keep hand edits, export the edited layers directly. The ground has matching DirectX normals and packed occlusion, roughness and metallic textures. Strata.py makes the shale maps using NumPy and Pillow.
2. Keep Brood.py beside BuildHollow.py. It defines the extended rooms, jump gaps, pits, patrol sites and sandfall positions. Run BuildHollow.py with Blender in background mode to regenerate the FBX files and Layout.json. BuildBreach.py is separate and handles only the surface.
3. Build the editor target to expose the batch helper. In an Unreal 4.27 working copy run ImportStrata.py's run(), PlaceWebs.py's import_silk() and AssembleHollow.py's build_cave() from the editor Python console. The last function rebuilds scenery while preserving existing spider encounters. Start from the saved SilkHollow map to retain their setup. Back up any manual layout changes before regeneration. Leave place_entrance() alone when the surface already contains the collapse actor.
4. Run VerifyHollow.py in the editor to check terrain heights, capsule sweeps, spider clearance, captive placement, routes and the entrance. It opens the cavern and then the surface map.
