# Reusable Battle Scene Actor — 9 December 2026

Created and saved **BP_BattleSceneActor** as the ready-to-place replica of testmap's **BATTLESCENE / BP_InteractionBattle2**. The existing manual actor and separate level actors remain available.

## Use and editing controls

In the Content Browser, open **Content → TurnBasedJRPGTemplate → Blueprints → Battle** and drag **BP_BattleSceneActor** into a gameplay level. It includes:

- **PlayerSpawn_01 … PlayerSpawn_04**, in the original player-slot order.
- **EnemySpawn_01 … EnemySpawn_04**, in the original enemy-slot order.
- **BattleCamera**, with the testmap camera position, rotation and settings.
- **PlayerForwardMarker**, used by the existing combat positioning logic.

Move or rotate the scene actor to move the full arrangement together. Each instance's editable Construction Script assigns its inherited spawn arrays, static-camera reference and forward-marker reference to its own child actors. Duplicating it rebuilds those references for the new copy.

Open **BP_BattleSceneActor → Components** to edit the attached layout. **BP_BattleSceneCamera → Camera (Inherited)** holds the preset camera's component settings. The source camera's field of view, aspect/projection and post-process settings were preserved. The existing **Radius** construction behavior remains: its default **15** matches the reference, and the inherited parent sets actor scale from Radius. Enemy definitions, transition/theme overrides and combat behavior remain in their existing systems. The scene uses the level's existing **BP_BattleController** through the inherited automatic lookup; it does not introduce another global battle controller.

For manual placement, keep using **BP_InteractionBattle**, with its separate **Enemy Spawn Locations**, **Player Spawn Locations**, **Static Camera** and **Player Forward Location** references. The new preset is the second option; no conversion of existing scenes is required.

## Confirmed implementation details

The original arrangement was grouped in an Outliner folder, but its parts were separate, unattached actors referenced by the battle instance. A folder does not instantiate those dependencies when another battle actor is placed.

The new Blueprint inherits **BP_InteractionBattle** and contains ten SCS Child Actor Components. Their relative transforms were captured from the actual reference actors, accounting for the source's scale of 15. Construction uses typed references to the owned actors; it does not search for arbitrary spawn points, cache references to the source map, or duplicate the battle controller. The camera preset inherits **BP_Camera**, retaining its existing behavior.

The editor check caught two instance-only camera values—DepthOfFieldFocalDistance and DepthOfFieldDepthBlurAmount—that UE4 recreated from class defaults when spawning the child camera. **BP_BattleSceneCamera** preserves editable camera-component settings as an inherited component-template override. This passed exact post-process comparison after reconstruction, duplication and a full editor restart.

The creator is in **ReditusBattleScenePreset.cpp**, in the existing editor repair plugin. **Reditus.CreateBattleScenePreset** captures the inspected source and saves the new assets; repeated calls preserve the current designer asset. **Reditus.VerifyBattleScenePreset** creates temporary instances, moves/rotates/reconstructs them, performs real editor duplication, checks owned references and camera settings, and cleans up. No new native runtime class was added. The layout and wiring remain editable in Blueprint.

## Verification and preservation

- VS2022 **Development Editor / Win64** final persistent build passed: `Saved/Logs/Dec9BattleSceneFinalBuild.log`. The focused editor-helper Live Coding patches also linked and applied successfully, each using only `ReditusBattleScenePreset.cpp.lc.obj`.
- The new assets compiled and saved. They passed normal placement, ordered 4+4 spawn mapping, move/rotation, reconstruction, actual editor duplication and distinct owned-reference checks. The camera matched the source's field of view, aspect/projection and complete post-process settings.
- The same checks passed again after a normal editor restart with the persistent DLL and saved assets.
- A short PIE setup check created two scenes. Both found the existing battle controller, appeared in existing interaction-battle class queries, and had **20 distinct owned parts** in total. The attached camera was accepted as the player view target and the camera manager reached its position. This checks runtime setup and camera compatibility, not a complete combat encounter in every level.
- All **70** original level actors and their transforms remained unchanged. The original battle assets, testmap package and **DemoDialogueWidget** were hash checked. No original scene actor was converted or removed; no test instance was saved.
- Five Blueprints already had unsaved work at inspection. Their loaded graphs and disk packages were backed up, then that existing work was saved before the necessary build/restart. No functions in them were changed for this feature. The main editor now has no dirty content or map packages.
- The four save files were restored and SHA-256 verified after the short runtime check, from the fresh **14:39 IST** baseline: `Saved/Temp/ReditusBattleScene/before_runtime_saves.json`. Never restore an older backup over newer user progress.
- Unreal is open outside Play, with **BP_BattleSceneActor** selected in the Battle folder. Legacy projectile/Cascade content and custom DemoDialogueWidget functions were preserved.

Loaded graph/disk backup: `Saved/ReditusBattleScene/Before_20261209_141413`. Earlier camera-capture version backup: `Saved/ReditusBattleScene/BeforeCameraCapture`. Consolidated evidence: [DEC9_BATTLE_SCENE_VERIFICATION.json](DEC9_BATTLE_SCENE_VERIFICATION.json). Existing project serialization, Rolly animation, patrol, quest and material warnings remain; a normal-save source-control checkout message also appeared for the new untracked assets, which were successfully written locally. The first runtime-check script needed a UE4 Python API correction; the final run passed without harness errors.
