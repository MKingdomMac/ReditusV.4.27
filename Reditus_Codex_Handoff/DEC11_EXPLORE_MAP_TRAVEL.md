# Explore character and map travel — 11 December 2026

The user reported that initial entry to Mountain2 worked, but traveling through a map exit could leave the explore character unset or show the wrong leader. They requested that the existing animation-facing direction be kept across travel. They explicitly chose travel direction rather than the destination PlayerStart's arrow.

## Confirmed causes

1. Mountain2's `IntroDone` return branch called `SetActorTransform` during Level Blueprint BeginPlay before the controller had assigned/possessed its explore pawn. The log showed the null-reference error before the controller's subsequent `possess` messages. The first-entry branch followed a different intro path and avoided that immediate transform.
2. `BP_JRPGGameInstance.LoadJRPGPlayerController` called `SetExploreCharacter` before restoring `ActivePartyCharacterIDs`, `UnlockedPartyCharacterIDs` and `PlayerUnitDataID`. The default controller roster starts with Odin, so a restored party led by another character could receive the default explore actor.
3. The new pawn initializes its existing animation direction from Game Instance `E_PlayerDirection`. The shared save/travel routine did not retain the outgoing pawn's direction. Door variants also have their own direction assignments, including fixed-direction presets; shared travel now retains the outgoing heading as the user requested.

## Saved changes and editing controls

- `BP_JRPGGameInstance`: moved the existing `SetExploreCharacter` call to the end of the `LoadJRPGPlayerController` restore chain, after the roster/data fields. `SavejRPGPlayerController` now copies the valid outgoing explore pawn's `E_PlayerDirection` into the Game Instance. No animation Blueprint was edited.
- `BP_JRPGPlayerController`: the existing Party Leader and Default Pawn branches emit the existing `OnPossessedCharacter` dispatcher after the explore reference/initialization is ready. Existing switch-character behavior is retained.
- Mountain2 Level Blueprint: `ReditusExplorePawnReady` updates the existing `Explore Character` cache whenever a new ready pawn is reported. The return-entry transform waits for valid controller/pawn references and executes once. `ReditusReturningToMap` captures the original return-entry condition; later character rebuilds update the cache without replaying entry placement. The first-entry cinematic path and the user's Testing event remain.
- Existing door `WhereTo?` and `door ID` settings still choose the destination and matching `PlayerStartTag` through the existing Game Mode. Sprite facing follows travel direction, not PlayerStart rotation. Fixed-direction door assignments are superseded by retaining the outgoing pawn's heading on the shared save/travel path.
- The repair is implemented by the editor-only `ReditusExploreTravelRepair.cpp` command `Reditus.RepairExploreTravel`. It backs up loaded graphs/disk packages, compiles and saves each changed asset. It is not an automatic runtime override, and the resulting Blueprint nodes remain editable.

## Live verification completed

- Normal Mountain2 first entry: possessed Odin, controller explore reference and Mountain2's cached reference agreed.
- Temporary PIE fixture used existing roster gameplay functions to put Airloft first with Odin second. Moving Airloft into Mountain2's actual `BP_skinneydooreastwest` Box invoked its overlap/Delay/ChangeMap path to Heremus. Airloft remained possessed, roster order remained `[Airloft, Odin]`, and Right was retained by the Game Instance and new pawn.
- Moving through Heremus's actual return door reached Mountain2's `Mountain2`-tagged PlayerStart. Airloft remained the leader, the return-entry gate was true, the level cache matched the current pawn, and Left was retained. No `Accessed None ... exploreCharacter` occurred during these door checks.
- Rebuilding the explore pawn after moving away from the entrance updated the cache and possession without replaying entrance placement. The final check preserved XYZ exactly. An earlier strict XYZ fixture check encountered ordinary vertical settling; the intended no-return-teleport check records horizontal preservation separately.
- The saved Mountain2 Testing event changed the Augustus main quest from Available to Active. Its actual “QUEST ADDED — Make It Home” banner was observed in the viewport. This also verifies the earlier quest-reference repair through a real saved level call.
- PIE ended normally. All 547 editor actors/classes/transforms matched the fresh baseline. No dirty project packages remained. All four pre-test save files were restored and SHA-256 verified from the fresh 22:09 baseline; fixture copies were retained. DemoDialogueWidget remained byte-identical.

These checks cover the current Party Leader mode and the Mountain2 ↔ Heremus route. They are not a playthrough of every map, door or quest. Existing Heremus NPC mobility/patrol warnings remain unrelated.

## Backups and evidence

- Fresh user-state backup (including the two previously dirty assets as loaded T3D): `Saved/ReditusTravel/Before_20261211_220907`.
- Exact loaded graph/disk package backups before repair: `Saved/ReditusTravel/Patch_20261211_222408`, including Mountain2 built data before its normal map save.
- Working reports, requests and fixtures: `Saved/Temp/ReditusTravel` (`initial_entry.json`, `heremus_entry.json`, `mountain2_return.json`, `rebuild_check.json`, `quest_live.json`, `saves_restored.json`, `editor_state.json`).
- `Saved/Logs/ExploreTravelFinalBuild.log`: persistent VS2022 Development Editor / Win64 build succeeded with 0 errors and 1 existing PaperZD/Niagara dependency warning.
- A fresh editor recognized `Reditus.RepairExploreTravel` as already applied and changed no further assets. The final state is Mountain2 outside Play, 547 preserved actors, no dirty project packages, and four matching pre-test save hashes.
- Final audit on the persistent DLL: 227 Blueprints, 323 valid constant quest references, 24 dynamic inputs, and 0 missing assets, legacy calls/queries or invalid quest references. Both `CompiledReferencesAndNotice` and `RuntimeAndSave` passed. Legacy asset type-mismatch load warnings remain.
- Consolidated evidence: [DEC11_MAP_TRAVEL_VERIFICATION.json](DEC11_MAP_TRAVEL_VERIFICATION.json).

The save baseline here supersedes the earlier 00:28 quest-repair baseline. Never restore either baseline over later user progress. No commit or push was made.
