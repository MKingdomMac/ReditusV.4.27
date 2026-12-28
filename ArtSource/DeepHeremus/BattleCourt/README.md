# Rose Viaduct

Open **DeepHeremus** and search the World Outliner for **DH | Rose Viaduct Battle Scene**. Select the actor and press **F** to frame the stage. The set is east of the playable landscape at (52800, −11800, 1370). Its scenery lives in **Deep Heremus / Rose Viaduct**.

The stage uses the original **BP_BattleSceneActor**. Its camera, forward points, and four starting positions on each side come from the Blueprint. To use it on another encounter, set that EnemyNPC's **Battle** reference to **DH | Rose Viaduct Battle Scene**. The enemy lineup stays on the NPC.

Sample Rose Viaduct encounters include `EnemyNPC13`, `EnemyNPC29`, `EnemyNPC20` and `EnemyNPC36`. The yard lookout `EnemyNPC1_2` and the Scrap Crew patrols now use [Last Span](../HighwayStage/README.md), the highway stage at `BP_InteractionBattle2`.

The **Terrace** folder contains the stone compass, tram gates, rose banners and vehicles. **Bridge** and **Skyline** frame the broken span. **Reverse** dresses the other camera angles. **Light** contains the local lights and a bounded post-process volume. The geometry has no gameplay collision.

The three original meshes in `/Game/Art/DeepHeremus/BattleCourt` use **M_DH_StatueSquare**, including its pixel atlas, normal map and packed occlusion, roughness and metallic channels. To regenerate the FBX files run `blender --background --factory-startup --python BuildCourt.py` from this directory. This replaces all three exports. Reimport individual meshes from the Static Mesh Editor.

Run **VerifyCourt.py** with **DeepHeremus** open via **File → Execute Python Script**. It checks the camera, spawn offsets, encounter assignments, collision and the local lighting volume. The script leaves the map unchanged.
