# Deep Heremus · Crown riders

Open the layered originals in Aseprite. The GIFs in `Previews` show clip timing. `Battle.gif` combines the throw, projectile and impact on a desert backdrop. `Throw.gif` shows only the six rider drawings. Only the transparent artwork is in the game sheets.

| Aseprite document | Canvas | Contents |
| --- | --- | --- |
| SlaveCrown | 64 × 64 | Original walker body, replacement band, green prongs. Front, left, right and back. |
| ScrapCrewWorld | 64 × 64 | Two riders. Idle and drive in four directions. |
| ScrapCrew | 256 × 192 | Idle, Drive, Throw, Hit and Down. Throw uses the whole canvas. The other tags export the central 192 × 160 area. |
| ScrapCrewRearWheel | 320 × 160 | RearWheel. Includes the forward movement through the tire strike. |
| FireFlask | 128 × 128 | Fly rotates in place. Burst is the impact. |
| FireFlaskArc | 352 × 240 | Arc travels independently of the riders. |

## Unreal Engine 4.27

In the Content Browser, start in `/Game/Flipbooks/EnemyNpcFlipbooks`.

- The existing walker uses `OverWorld/DeepHeremus/SlaveCrown/SlaveCrown`. The import keeps the original 216 × 288 layout of twelve 72 × 72 cells. The Aseprite export puts each 64 × 64 drawing four pixels from the left and eight from the top of its cell, preserving the foot line.
- The mounted map animations are in `OverWorld/DeepHeremus/ScrapRider`. Look for `F_ScrapCrewWorld_FrontDrive` and its other directions and idle poses.
- The battle set is in `SideViewBattler/DeepHeremus/ScrapRider`. Search for `F_ScrapCrew` or `F_FireFlask`.

The flipbooks have a centre pivot, one source pixel per Unreal unit and a 20 Hz timeline with variable key durations.

### Overworld patrols

[View the patrol map](Previews/Patrols.svg) · [See a crew on the highway](Previews/BikePatrol.png)

In `DeepHeremus`, open **Deep Heremus → Scrap Riders** in the World Outliner. **Northern Highway** has North01 through North09 on Northwest Pass. **West Road** has West01 through West03 on the route toward Cable Bend. Each crew is one level-1 encounter with both riders on the same bike.

Each `BP_ScrapCrewExplorer` has its own `PatrolPath` actor with eight local **Path Points** and looping enabled. To adjust a turn, select the matching **Route** actor and move its point. To relocate a whole patrol, move the route and crew together. The crews use `AIControllerMediumSpeed` and the existing DeepHeremus battle setup.

The explorer and its four-direction `ScrapCrewOverworldAnimBp` are in `/Game/OverworldBlueprints/NPCs/MovingEnemyNpc/DeepHeremusEnemyOverworld`. The map uses Pixel2D for idle and driving, and contact starts the PaperZD battle below.

### Battle setup

Choose **DT_Enemies → ScrapCrew** in an encounter's **Table Enemy Spawns** to use the Rediit Scrap Riders. The two riders share a turn and an HP bar. No map placement is required to use the row in a battle.

| Asset | What to edit |
| --- | --- |
| `DT_Enemies` → `ScrapCrew` | Stats, rewards and attack weights. The empty skill slot is the normal tire strike (60%). The special is Molotov Cocktail (40%). |
| `DT_Skills` → `MolotovCocktail` | Fire damage to all foes on impact. The initial multiplier is 1.0 and the skill costs 0 MP. |
| `DT_Projectiles` → `MolotovCocktail` | Flight speed, hit sound, particle effect and effect scale. |
| `ABP_ScrapCrew` | PaperZD state machine and the `LaunchFlask`, `TireStrike` and `Collapse` notify graphs. |

The animation source, Blueprint and sequences live under `/Game/TurnBasedJRPGTemplate/Animations/2DAnimations/BattleAnimSources/EnemyUnits/DeepHeremus/ScrapCrew`.

### Battle clips

| Action | Unreal flipbook | Drawings | Duration | Playback |
| --- | --- | --- | --- | --- |
| Idle | `F_ScrapCrew_Idle` | 6 | 0.90 s | Loop |
| Move forward | `F_ScrapCrew_Drive` | 8 | 0.80 s | Loop during travel |
| Throw | `F_ScrapCrew_Throw` | 6 | 0.70 s | Once |
| Move forward and strike | `F_ScrapCrew_RearWheel` | 16 | 1.20 s | Once |
| Take a hit | `F_ScrapCrew_Hit` | 6 | 0.40 s | Once, then idle |

The existing Down clip remains available. Idle keeps the wheels still. At the end of Hit, the riders settle back into the first idle drawing.

### Throw timing

The passenger keeps his left hand on the driver's shoulder and throws with his right. The six drawings show the dip, reach back, raised elbow, overhead pass, release and forward reach. The small streak appears on the release drawing. The bottle is a separate animation from that point onward.

In battle, `AZ_ScrapCrewThrow` plays once. At **0.40 s**, drawing 5 starts and PaperZD fires `LaunchFlask`. The release point is (130, 38) from the top left of the 256 × 192 cell. The projectile plays `F_FireFlask_Fly` as it arcs to the centre of the active party. On landing, `F_FireFlask_Burst` plays once and `P_ScrapCrewFire` appears at each eligible target. Damage resolves once per target at that moment.

The Aseprite preview uses `F_FireFlask_Arc` for a fixed flight of 0.90 s. It places the arc's centre 126 pixels right and 26 above the crew pivot, then starts the burst at **1.30 s**, 260 pixels right and 31 below the pivot. Keep that clip out of the PaperZD graph to avoid showing two bottles.

### Tire strike timing

Play `F_ScrapCrew_RearWheel` once. Its pivot matches the main crew pose. The forward movement reaches 61 pixels. The brightest contact frame starts at **0.85 s**, and the clip ends at 1.20 s. Both attacks finish without a return sequence.

## Art edits

The .aseprite documents are editable masters. Use `Export.lua` in Aseprite with the script parameter `root` set to the absolute path of this folder to regenerate the sheets and timing file. `Previews.lua` composes the GIFs using the same sheets. `Frames.txt` records each strip's group, tag, frame durations in 50 ms ticks, cell width, cell height and column count. Aseprite edits to the artwork can be reimported as textures. Timing or layout changes also require updating the Paper2D keys or slices.

The drawing scripts `Crown.lua`, `Build.lua`, `Battle/Build.lua` and `Battle/VFX.lua` rebuild masters from the source art and drawing code. Running those scripts overwrites hand edits to the corresponding masters. `Original` holds the two original art references.
