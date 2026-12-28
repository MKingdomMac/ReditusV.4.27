# Last Span

Open **DeepHeremus** and search the World Outliner for **DH | Last Span Highway Battle**. The stage is at (66500, −35800, 2200), outside the exploration routes. Its props are in **Deep Heremus / Last Span**. The stage faces away from the low sun to keep the characters clear of the map's golden light shafts.

## Assigning an encounter

Select an EnemyNPC and set **Battle** to **DH | Last Span Highway Battle**. Edit the enemy list and patrol on that NPC. The scene is a **BP_BattleSceneActor** instance at the original **BP_InteractionBattle2** object path. It uses the inherited battle controller, camera, forward points and four spawn markers per side.

The assignment list in [Assigned.json](Assigned.json) covers the 12 Scrap Crew riders, four highway patrols, the dock group and 18 West Salvage Yard lookouts. Rose Viaduct still serves the town and the other approaches. If you move an encounter between stages, adjust the list to match its intended destination.

## Editing the scenery

The new deck and suspension pylons use the highway's **M_DH_Dustway** material. Edit [BuildSpan.py](BuildSpan.py) and run `blender --background --factory-startup --python BuildSpan.py` in this folder to regenerate both FBX files. Reimport the corresponding static meshes in **Content / Art / DeepHeremus / HighwayStage**. The scenery has collision disabled and the post-process volume is local to this set.

### Sandstorm

[See the storm from the battle camera](LastSpanStorm.png). The **DH | Last Span | Sandstorm** actor is under **Deep Heremus / Last Span / Weather**. It sits 26 metres behind the battle origin, past the broken flyover. The bridge rail and both teams stay in front of the dust.

The actor uses the existing **SM_SandStormPlane** mesh. Tune **Sand Tint**, **Opacity** and **DepthFade** on **MI_DH_SpanSand** in **Content / Art / DeepHeremus / HighwayStage**. Its parent **M_DH_SpanSand** is a local copy of **HeremusDustCloud** with a tint control. The original storm used in the world and cinematics stays independent.

With DeepHeremus open, run [VerifySpan.py](VerifySpan.py) using **File → Execute Python Script**. It checks the encounter assignments, camera, spawn offsets, storm, collision, material and lighting volume without changing the map.
