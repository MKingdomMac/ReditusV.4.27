# Core, Landscape, enemy levels and defense — 5 December 2026

Continue the existing Reditus task with standing authorization. Preserve editable DemoDialogueWidget functions; use VS2022 Development Editor / x64 and Unreal Live Coding; save after each objective. No commit or push was requested.

## Core installation — saved and verified

Two confirmed causes were repaired. The October conversion discarded five authored CoreAffinity maps when float multipliers became native response enums. Exact values were recovered from git `1f3e2560c^`. BP_RobotCoreBase also exposed unrelated zero/false inputs on its Set Members node; it now changes only CurrentUnitAffinity and IsCoreInstalled, with invalid-recipient/empty-map guards. The original editable Blueprint event, particle effect, popup and item-use delegate remain.

All five core defaults and DT_RobotCores, DT_UsableItems and DT_ItemRegistry rows are saved. All 122 non-core rows were preserved. Author affinities in each core Blueprint's Class Defaults > CoreAffinity. `Reditus.RepairCoreItemRows` synchronizes the five rows into the tables. Installer: `Reditus.RepairCoreInstaller`. Backups: `Saved/ReditusCoreInstallation`.

The real inventory installed Heremus Rover Core x1 on Augustus, confirmed “New Core Installed!”, consumed exactly one core and preserved HP 110 / MP 50. An actual battle created Augustus with `{Lightning: Weak, Earth: Resist, Wind: Resist, Holy: Weak}`. Native regression covers all five cores, unrelated fields, 150/50 weakness/resistance damage and serialized reload. Its isolated presentation fixture explicitly expects five input-mode errors; the actual popup worked.

Evidence: `Saved/Temp/ReditusNewObjectives/core_ui_verified.json`, `core_direct_rows_result.txt`, `defense_actual_battle.json`.

Do not rerun the old Saved `repair_core_data.py` JSON import. UE4.27 selected the wrong parser despite returning success. Tables were restored before the verified native row repair.

## Native Landscape square painting — saved prototype

Open `/Game/Reditus/Landscape/L_SquareTilePreview`. Enter Landscape (Shift+2) > Paint, select Circle brush and the Tile layer. In the main Landscape Tiles toolbar menu, enable Square grid painting and choose cell size in Landscape quads (default 8). Native strength, Shift erase and Undo transactions are retained. It paints Landscape material-layer weights; it does not place the mesh tiles from Tile Map mode.

The preview map, material and layer-info assets are saved. Actual painting produced a square; Ctrl+Z removed it, Ctrl+Y restored it, and Ctrl+S saved it. SquareGrid regression covers negative coordinates, dragged segments, bounds clipping and empty rectangles. A complete dragged row was not visually verified. No engine source changed.

Implementation: `Plugins/TileMapEditor/Source/TileMapEditor/Private/ReditusLandscapeTiles.cpp` and `ReditusLandscapePreview.cpp`. Other tools and disabled brushes delegate to native behavior.

## Roaming enemy level labels — saved and checked in gameplay

EnemyNPC's ReditusOverworldEncounterComponent exposes ShowLevelLabel, height, world size, color, distance and LevelOverride. LevelOverride affects display only. Actual levels come from TableEnemySpawns or nested legacy weighted ranges: fixed “Lv. N”, ranged “Lv. min–max”, unconfigured “Lv. ?”.

Faint camera-facing text sits above the Pixel2D bounds, hides outside exploration, and measures range from the player in the map plane. All five inspected testmap NPCs resolve to level 1. Labels were visible in the larger gameplay viewport. The focused centering change uses sprite bounds instead of the offset collision capsule.

## Three squads / three routes — saved and gameplay verified

Place `/Game/Reditus/Defense/BP_ThreeRouteDefense`; no fixture was inserted into a story map. Assign Objective and exactly three Routes, each with existing EnemyNPC attackers, ordered waypoints and advance speed. Choose SetupMode:

- Fixed Squads: exact unit IDs and relative StartTransform for each squad. RequestStart skips setup.
- Reserve Draft: three empty squads, current reserves only, active IDs excluded, unique assignment, removal/reassignment, minimum one unit per squad. MaximumSquadSize is configurable from 1 to 4 for the existing four-slot battle layout. Insufficient reserves leave the encounter unstarted and display the deficit.

Call RequestStart from Blueprint or enable AutoStart. Keys 1/2/3 switch squads in exploration; battle command keys retain their behavior. All routes advance, including during another squad's battle. Any objective breach fails. OnDefenseStarted, OnDefenseSucceeded, OnDefenseFailed and OnSquadChanged are designer Blueprint/quest hooks. Use in-map battles; off-level map-travel battles were not integrated or tested.

Assignments never write or reorder ActivePartyCharacterIDs or UnlockedPartyCharacterIDs. Fixed mode, keys, camera and movement passed live checks; Augustus moved 145.56 world units. The selected squad alone supplied the actual battle party while other routes advanced. Draft UI passed assignment, removal, reassignment, deployment and all switch keys. A runtime-only third reserve was added for this fixture and was never saved as player progress.

Version-2 `Reditus.InstallDefenseEncounter` saves local battle lookups, normal-roster removal/replacement guards and local defeat handling. The legacy loss broadcast originally opened global Game Over for a local squad. Its guarded branch now uses the existing Flee/return flow; ordinary defeats keep the original branch. Actual replay returned to Odin, preserved both ordered rosters, cleared the local battle roster, destroyed local pawns and removed temporary unit data. The HUD hides during menus and battle. Backups: `Saved/ReditusDefense/20261205_125647` and `20261205_FinalMaps`.

The first placement failure was a Python fixture issue: `unreal.Transform(location=...)` defaults to zero scale here. Helpers now specify scale (1,1,1), with starts on the small platform. No gameplay pawn-spawn change was needed for that issue.

Evidence under `Saved/Temp/ReditusNewObjectives`: `draft_deployment.json`, `draft_return_verified.json`, `defense_cleanup.json`, `defense_movement.json`, `defense_actual_battle.json`.

## Validation and preservation

All four focused regressions passed after the version-2 upgrade and again after a clean editor restart using the persistent build: Items.CoreInstallation, Defense.ReserveDraft, Defense.FixedSquadsAndRoutes and Landscape.SquareGrid. Fixed/route fixtures have non-initialized actor replication warnings. Latest report: `Saved/Tests/Dec5PersistentReload/index.json`. Both saved Blueprint hook versions reloaded as 2; the reusable defense Blueprint and Landscape preview reloaded. The installer correctly reported already installed without changing assets. Final evidence: `Reditus_Codex_Handoff/DEC5_FEATURE_VERIFICATION.json`. Unreal remains open with one editor instance.

Persistent VS2022 Development Editor / x64 build PASSED: zero errors, one existing PaperZD/Niagara dependency warning. Log: `Saved/Logs/Dec5FeatureFinalBuild.log`.

After stopping PIE, all four protected saves were restored and hash-verified against `Saved/Temp/ReditusMigration/overworld_save_backup.json`. The editor map retains its original 70 actors, with no additions, removals or transform changes. testmap was backed up and saved after Blueprint reinstancing. Final checkpoint reports no dirty maps/content. DemoDialogueWidget was untouched by these objectives.

Existing unrelated issues: optional uncompiled quest row NewReditusQuestAsset; some testmap TableEnemySpawns rows fail while a separately authored enemy still spawns; earlier item-struct serialization errors; PaperZD's missing Niagara dependency declaration. Focused checks do not establish a clean cook.
