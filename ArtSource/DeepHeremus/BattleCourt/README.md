# Rose Viaduct

Open **DeepHeremus** and search the World Outliner for **DH | Rose Viaduct Battle Scene**. Select the actor and press **F** to frame the stage. The set is east of the playable landscape at (52800, −11800, 1370). Its scenery lives in **Deep Heremus / Rose Viaduct**.

The stage uses the original **BP_BattleSceneActor**. Its camera, forward points, and four starting positions on each side come from the Blueprint. To use it on another encounter, set that EnemyNPC's **Battle** reference to **DH | Rose Viaduct Battle Scene**. The enemy lineup stays on the NPC.

| Existing encounter | Enemy NPC actor name |
| --- | --- |
| Slave Crown group | `EnemyNPC1_2` |
| Giant Sandworm | `EnemyNPC13`, `EnemyNPC29` |
| Macy | `EnemyNPC20` |
| Aranea and Baby Aranea | `EnemyNPC36` |

These five encounters previously used `BP_InteractionBattle2`. The Scrap Crew patrols retain their own battle references.

The **Terrace** folder contains the stone compass, tram gates, rose banners and vehicles. **Bridge** and **Skyline** frame the broken span. **Reverse** dresses the other camera angles. **Light** contains the local lights and a bounded post-process volume. The geometry has no gameplay collision.

The three original meshes in `/Game/Art/DeepHeremus/BattleCourt` use **M_DH_StatueSquare**, including its pixel atlas, normal map and packed occlusion, roughness and metallic channels. To regenerate the FBX files run `blender --background --factory-startup --python BuildCourt.py` from this directory. This replaces all three exports. Reimport individual meshes from the Static Mesh Editor.

Run **VerifyCourt.py** with **DeepHeremus** open via **File → Execute Python Script**. It checks the camera, spawn offsets, encounter assignments, collision and the local lighting volume. The script leaves the map unchanged.
