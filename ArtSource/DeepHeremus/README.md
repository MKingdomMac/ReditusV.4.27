# Deep Heremus · Northern oasis

Open **DeepHeremus** in Unreal. From the previous travel point at (11568, −21516, 1150), follow the flower carvings north. The path crosses the landscape edge at Y = −25200, passes between two pillars and reaches the rose at (11558, −28986, 1191). The waterworks sit on the far bank.

## Editing the area

* The southern approach belongs to the persistent map. The basin belongs to the always-loaded **NorthernOasis** sublevel in `/Game/Art/DeepHeremus`. Both are visible together in the Levels window. Keep the sublevel's transform at identity. The original **DesertRose** map remains the independent title area.
* Search **DH |** in the World Outliner for the bank and scenery. Search **Heremus Rose | North bank** for the interaction. The waterworks and pillars have attached player blockers. Keep the path between them clear.
* The local **BP_NorthRose**, **LS_Oasis_FirstVisit** and **LS_Oasis_PickRose** use the existing interaction and two scenes. Their world offset from the source layout is (10800, −29400, 1000). The cameras and sequence actors are in the same sublevel. If moving the interaction, also check its movement destination, the level script's teleport and the DeepHeremus objective marker.
* After changing walkable surfaces, build paths with the persistent map and sublevel visible and save both. Check the return walk, the first visit, pickup and a save reload in play mode.

## Art sources

[Unreal motion preview](RoseSpillway.mp4) · [Unreal still](RoseSpillwayUnreal.png) · [Approved concept](Concepts/RoseSpillway.png) · [Blender preview](RoseSpillwayPreview.png) · [Editable model](RoseSpillway.blend) · [Pixel atlas](T_DH_Spillway.png)

Search **DH | 01 Rose Spillway** to frame the aqueduct. Its pivot sits on the pool surface at (10443, −31075, 1101). The two drops use **M_DH_SpringFlow** with a scrolling [stream texture](T_DH_SpringFlow.png). The wheel turns clockwise and the smaller rear gear turns counterclockwise. **M_DH_Spillway** reads the atlas alpha for cutouts and material finish. Stone is opaque, copper uses intermediate alpha, and holes are transparent.

The two moving meshes **DH | Rose Wheel** and **DH | Rose Gear** are attached to the spillway. In the Details panel, select **Spindle** and change **Rotation Rate** on the **Pitch** axis. The wheel defaults to −12°/s and the gear to +18°/s. One wheel revolution takes 30 seconds. The moving meshes use no collision. The parent owns the fixed player blocker. The wheel turns in Play or Simulate. In the Blender file, play the timeline to see the same motion.

The **RoseBasinTint** component on the spillway affects only scene tint around the pool. Its non-colliding parent sphere is centred at (11270, −29600, 1800). The tint fades over 14 metres beyond the 24.5 metre radius. Set the component’s Blend Weight to zero to preview the original Deep Heremus tint. **PoolBounce** on **M_DH_Spillway** controls the painted fill in the arch shadows.

Use a fresh Blender background process for each generator. Each resets the Blender scene. `RoseSpillway.py` exports the aqueduct, wheel, gear and both textures. Only the mesh is exported. The preview pool stays in Blender. `Waterworks.py` builds the outlet, pier and rose pillar along with the retired pump. `NorthBank.py` reads the sampled heights in `NorthBank.json` and exports the bank and its terrain texture. Import the bank with complex collision as simple.

The placement CSVs list mesh key, world X, Y, Z in centimetres, uniform scale, yaw in degrees and group. These are initial positions for reference. The map is authoritative for subsequent edits.


## Northwest Pass

In **DeepHeremus**, search the Outliner for **Northwest Pass**. The road belongs to the always-loaded **NorthernOasis** sublevel. Follow the cracked highway west from the airship dock near (14100, −18270). Three patched sections carry the party onto the pass. The road widens at (9377, −18285), turns north, then winds northwest along the ridge and descends at (−12283, −12958).

[Highway/Pass.py](Highway/Pass.py) reads the original [RidgeRoad.csv](RidgeRoad.csv) in Blender 5 and exports the new road, steam lorry and runabout. [Pass.csv](Highway/Pass.csv) records the finished centerline and half widths in centimetres. Keep the road actor at (−1273, −21145, 723) with zero rotation and unit scale. Its repairs sit between the three original dock spans. The two **Stranded** vehicles and three **West escarpment** sections are separate actors in the persistent level.

The assets live in `/Game/Art/DeepHeremus/Highway`. Both deck materials use [Dustway.hlsl](Highway/Dustway.hlsl). The old spans retain their original color atlas, and the new mesh uses the original ridge atlas for its masonry. [Salvage.hlsl](Highway/Salvage.hlsl) shades the vehicles. [Bank.hlsl](Highway/Bank.hlsl) softens the dune pattern along the footpath on a local copy of the approach material. The shader files mirror Custom nodes in the materials. Paste changes into those nodes and compile in Unreal.

The movement check used Odin's normal movement input from the easternmost dock span to the western landing. It did not test the optional bet, recalculate navigation or run the rose scenes.

## West Salvage Yard · Find Something Nice

At the bottom of Northwest Pass, turn left on screen and walk west between the road and the small rock outcrop. The save point and fast travel are beside the bet at (−15400, −13030). Look for the two pennants on the broken piers and head north through the gate. Take the middle lane through the wrecks or follow the outer road past the machinery. The cache sits in front of the mill at (−21670, −20630). Return through the same gate.

![Two red pennants mark the west yard entrance. The ore mill is at the back, beside the water tower.](WestSalvageYard.png)

The yard is in the **DeepHeremus** persistent level. In the World Outliner, expand **Deep Heremus / West Salvage Yard**. Select **FindSomethingNice** and press **F** for the entrance. Search **WY |** for the scenery. The cover actors have a **YardCover** box that moves with the mesh. Rebuild paths after moving cover or patrol points.

* **Bet** contains the special player start, travel and save actors, supplies, cache, navigation blocker and two triggers. Keep the rectangular **RuinsWatchArea** trigger aligned with the patrol grounds. The return trigger crosses the gate on its south side.
* **Scenes** contains the original three sequence actors, two cameras and both groups of characters. The camera offsets are on the placed sequence instances. The level Blueprint holds the three player destinations for the start, spotted and clean return scenes.
* The entrance supplies contain two Medkits. Returning early without the far find leaves an unseen attempt open. The far find grants the Scorpion Rifle. A clean return earns the Angelus Ring. A spotted return closes the bet without the ring. The Scorpion Rifle has its own display name in DT_Equipment.

**RuinsLookout** marks the 18 patrols. [ReditusRuinsMap.cpp](../../Source/Chapter1Reditus/Overworld/ReditusRuinsMap.cpp) reads the current perception angle, range, direction and sight stimulus. The amber map wedge turns red on detection. A fan of 25 horizontal visibility traces estimates cover, so steps and changes in elevation can produce small differences from AI perception. The AI reports the actual sighting. No trigger or loss is inferred from the drawn wedge.

Build **Chapter1ReditusEditor** before loading the updated level from source. The level Blueprint calls the native cache check, and the HUD uses the existing MinimapPlugin.
