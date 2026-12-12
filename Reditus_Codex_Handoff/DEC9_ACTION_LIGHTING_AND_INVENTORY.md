# Confirmed-action AMP lighting and inventory repairs — 9 December 2026

This supersedes the earlier AMP lighting timing and AMP 3-only camera requirement. The user now wants environmental changes during confirmed actions, a small AMP 2 camera shift, and the stronger AMP 3 presentation.

## AMP presentation

The previous presentation combined strong scene color reduction, exposure reduction, and light-intensity reduction. Lit sprites were darkened along with the scene. Its world strength also followed draft/queued AMP and was reset by a temporary skill camera. These were separate from the action token that retains committed AMP.

`ReditusAmpPresentationComponent` now has a separate confirmed-action strength envelope. Menus, AMP adjustment, queued preparation, and targeting do not darken the world. The envelope starts during the confirmed camera lead-in or actual action dispatch and follows the retained committed AMP through execution. A temporary skill camera can retain the action lighting without receiving the battle-camera orbit. Draft AMP still drives the existing local aura and particle escalation.

Readability defaults are World Dimming **0.18**, Environment Light Dimming **0.35**, and Exposure Reduction Stops **0**. These settings reduce the stacked darkness; they do not use a stencil to exempt sprites from all scene grading. The actual loaded battle-controller component was checked against these defaults.

AMP 2 uses **6 degrees / 1.2 seconds**. AMP 3 uses **22 degrees / 2.2 seconds**. The return remains **0.85 seconds**. The existing action-token ownership, opposite enemy direction, one transition per confirmed action, sprite facing, and smooth restoration remain centralized. Attack, Skill and Overdrive use this path; menu navigation and preview do not.

Editing controls: select the battle controller's **Reditus Amp Presentation** component, then **Lighting**, **Camera**, **Particles**, and **Blending**. `Level2OrbitDegrees` and `Level2OrbitSeconds` tune the small shift; `OrbitDegrees`, `OrbitSeconds`, and `CameraReturnSeconds` tune the stronger orbit and return. Existing skill, audio, animation, Cascade and projectile assets remain in their original systems.

Reference reviewed: [the user's Octopath combat video](https://www.youtube.com/watch?v=PjNxKXBPklc), including the boosted attacks around 3:10–3:13. The footage demonstrates contrast and timing; it does not establish their engine implementation.

## Combat Phoenix Down target selection

KO actors can leave both the active `playerUnits` list and the HUD's valid card actor references. Their IDs remain in this battle actor's `DeadCharactersByID` map, and the corpse actor remains until the existing Phoenix Down flow finishes.

The dead-only item target source now also resolves those retained corpse actors. Both the saved KO ID and matching battle controller are required. Living units and actors from another battle are excluded. The original editable `BP_PheonixDown` spawn, effects, item use and ATB registration logic was preserved; that Blueprint package is unchanged.

Editing controls: the `PheonixDown` row in **DT_UsableItems** supplies the table filter and legacy class; the combat HUD also checks the legacy class's Dead filter. `BP_PheonixDown` still owns the revive behavior. The native HUD presenter only repairs which eligible actors are offered. The user subsequently clarified an explore-mode failure: that table filter was still Alive. The separate saved correction and live inventory test are documented in [DEC9_EXPLORE_REVIVAL.md](DEC9_EXPLORE_REVIVAL.md).

## Core acquisition

The test map's **BP_Chest_5** placed `BucketofBoltsCore` in **Recipe Loot**, with a DT_RobotCores handle. That flow grants recipes, so it did not add an installable core to the usable inventory. The core display watcher correctly saw zero usable quantity and hid the core row.

The placed chest now has exactly one core in **Usable Item Loot**, using **DT_UsableItems:BucketofBoltsCore**. Its existing empty None/0 usable slot was reused. The recipe list retains AntidoteCraftRecipe; all other loot and quantities were preserved. The map and its associated build-data package were saved. No free core was added to the user's save game.

Normal proximity interaction, chest confirmation and inventory opening verified the core quantity **0 → 1**, its inventory profile, and recipient Current/After preview. Installing on Airloft showed the existing success dialog and removed the spent core row. The existing core-installation and affinity-preview regression tests passed.

Editing controls: placed chest **Usable Item Loot** grants installable cores. **DT_RobotCores** defines their affinity profiles; **DT_UsableItems** and the item registry provide the usable item definition. Profiles replace affinities and may include weaknesses, as shown in the preview.

## Inventory selection and scrolling

The original Up macro wrapped the first row to the last. Hidden or collapsed rows also remained in `itemUIs`, so navigation could select a row without a visible item. Animated scrolling allowed the cursor and selected row to separate temporarily. Mouse-wheel scrolling additionally moved the ScrollBox independently of the selected item.

`MoveInventorySelection` bounds the index, skips hidden/collapsed rows, calls the existing editable highlight/detail functions and reveals the chosen row immediately. `Reditus.RepairInventoryNavigation` backed up, compiled and saved the two Up/Down event hooks in **BP_ItemDetails**. It is idempotent and refuses to run during Play.

Wheel input over the actual inventory ScrollBox now uses this same bounded selection. The Slate input handler checks the widget path under the pointer, so it does not capture scrolling over other panes or a modal picker. Designer functions remain editable; the original functions were not replaced with generated C++ implementations.

Live Up/Down checks passed at both ends of a 21-row inventory, including 40 repeated Down and 40 repeated Up events. Up at the first row remained selected. The selected index and highlighted object matched throughout.

## Build, checks and preservation

- VS2022 Development Editor / Win64 persistent builds succeeded, including **Dec9FinishMainBuild.log**.
- The focused wheel change also linked and applied successfully through Unreal Live Coding. Its manifest contained only `ReditusPauseMenuStyle.cpp.lc.obj`.
- Final isolated report: `Saved/Temp/ReditusDec6/Verification_20261206_050311/Saved/Tests/Dec9WheelFinal/index.json`: **7 succeeded, 0 failed, 0 not run, 0 test warnings/errors**. Coverage: AMP confirmed-action camera, rear-contact cue, core affinity preview, core installation, inventory navigation, revival targets, and Confusion control/actions.
- Runtime, UHT and tests are compatible with this UE 4.27.2 project. Existing startup serialization, PaperZD, optional material, patrol and quest warnings remain. Passing test results are not a clean-project or full-cook claim.
- Protected asset hashes match the fresh baseline for **DemoDialogueWidget**, BP_UnitButtonList, BP_PheonixDown, BP_JRPGPlayerController and BP_PlayerUnitBase. Only the intended test map and BP_ItemDetails packages differ among the protected comparison set. DemoDialogueWidget functions remain editable and byte-identical. Legacy projectile/Cascade content was preserved.
- Current save baseline is `Saved/Temp/ReditusDec9/finish_before_live_saves.json`, backed up at **08:45 IST on 9 December**. Four saves were restored and verified after the earlier gameplay check. Do not restore older Dec8/Dec9 backups over newer user progress.

## Final live check and save

The final persistent build was played in testmap. AMP 2 and AMP 3 Fire3 each dispatched once, at approximately **6°** and **22°**, respectively. Four draft/targeting observations had **zero world effect and zero orbit**. Both actions returned to the original camera yaw, zero orbit and zero lighting strength. Sprites were visually inspected and remained visible at both tiers, including the full AMP 3 hold state. Odin's existing hold/release skill input was used to complete both actions.

Caeser was KO'd through the existing SetHP/rolling-HP/death flow. He left `playerUnits`, was offered as a Phoenix Down target with HP 0, and was revived as a replacement actor. His KO entry cleared, the replacement registered with ATB, and Phoenix Down quantity changed **3 → 2**.

The actual BP_ItemDetails widget was also checked with a transient long-inventory fixture and the normal native style/input hooks. Mouse-wheel Down moved selection to **index 5**, Up returned it to **0**, and further Up kept it at **0**. The highlight object matched the selected visible row in all three observations. Temporary item quantities and gameplay changes were discarded.

Final Save All succeeded with **70 actors, unchanged transforms, and no dirty map/content packages**. All four save files were restored byte-for-byte to the fresh 08:45 IST baseline after the final check; restoration was verified at 09:20 IST. The editor remains open outside Play on the test map. Detailed evidence: [DEC9_ACTION_LIGHTING_AND_INVENTORY_VERIFICATION.json](DEC9_ACTION_LIGHTING_AND_INVENTORY_VERIFICATION.json). Raw traces and `final_saved.json` are under `Saved/Temp/ReditusDec9/`.

Live presentation was checked in testmap; other levels may need designer tuning. Enemy direction and action-token/multi-hit protection were checked by automation, rather than a new complete normal-AI enemy AMP 3 playthrough. The raw live trace includes recoverable verification-script API/JSON-read errors; these are distinguished from the passing gameplay assertions in the evidence summary.

The combined battle-area/camera/spawn rig and the larger older quest/encounter backlog are separate unfinished work. This report does not mark that backlog complete.
