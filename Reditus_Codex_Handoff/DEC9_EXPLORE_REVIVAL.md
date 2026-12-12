# Explore inventory revival — 9 December 2026

The user's screenshots show an explore-mode inventory problem. The earlier combat revival repair and combat test did not cover this menu.

## Confirmed cause and editing control

**DT_UsableItems → PheonixDown → Unit Filter** was **Alive**. The existing **BP_PheonixDown** class default was **Dead**. Explore-mode **BP_ItemDetails.UseItem** reads the table filter, passes it through **BP_JRPGFunctionLibrary.GetFilteredPlayerUnits**, and supplies those IDs to **BP_UnitButtonList**. Consequently Airloft at 0 HP was excluded while living characters were offered. The native combat HUD also checks the legacy item class's filter, which explains why the earlier combat test passed.

Changed that one table row's **Unit Filter** to **Dead** through Unreal's data-table editor and saved the table. All other item-row filters match the before-inspection values. Target scope, item class, revival amount, editable Blueprint functions and combat mechanics were preserved. This data-only change requires no C++ build or Live Coding patch.

## Live explore-mode verification

Played testmap through the normal pause menu → Items → Pheonix Down → recipient selection. The test temporarily set Airloft to 0 HP and disabled roaming enemy encounters only in the PIE world so the check remained in exploration.

- The recipient picker contained **Airloft only**, at **0/90 HP**, and excluded all living units.
- Canceling kept Airloft at 0 HP and the item count at **3**.
- Reopening and confirming revived Airloft to **1/90 HP**, using the existing revival amount, and reduced Phoenix Down from **3 → 2**.
- Returning to the main party menu displayed Airloft at **1/90 HP**.
- Other units' HP, all MP, and active/reserve roster membership and order remained unchanged.
- Play ended normally. All **70** original actors and their transforms match the fresh pre-test baseline. The data table is saved; no runtime fixture was saved.

The four save files were archived after testing, restored from the fresh **09:53 IST** backup and SHA-256 verified. The current manifest is `Saved/Temp/ReditusExploreRevival/before_play_saves.json`; do not restore earlier Dec8/Dec9 backups over it or newer user progress.

## Preserved editor work and evidence

Five Blueprints were already dirty before this task: BP_ItemDetails, BP_UnitButtonList, BP_PauseMenu, BP_JRPGFunctionLibrary and BP_PheonixDown. Their loaded graphs were exported and their disk packages backed up before editing. Their existing unsaved changes remain open in Unreal; Save All or an editor restart was deliberately unnecessary. This task saved only DT_UsableItems among project assets. Custom DemoDialogueWidget functions and legacy projectile/Cascade content were not edited.

Loaded-graph/disk backup: `Saved/ReditusExploreRevival/LoadedGraphs_20261209_094715`. Live evidence: `Saved/Temp/ReditusExploreRevival/live.json`. Consolidated evidence: [DEC9_EXPLORE_REVIVAL_VERIFICATION.json](DEC9_EXPLORE_REVIVAL_VERIFICATION.json).

The existing quest-catalog and empty patrol-path warnings appeared during this test; this is not a clean-project warning claim. No test-harness errors occurred. The check covers this explore inventory flow on testmap, not every item, level or save slot.
