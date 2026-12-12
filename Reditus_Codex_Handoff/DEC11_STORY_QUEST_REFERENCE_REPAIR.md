# Story quest reference repair — 11 December 2026

The Mountain2 node failed before the user split its Quest pin. The December 6 saved snapshot and the current asset both contained `(DataTable=None,RowName="Story_MainQuests_AugustusGoesHomeQuestBp")`. The row name alone cannot identify a quest. `AddStoryQuest` returned false, so neither a running quest nor its Added notification was created. The outgoing execution wire still continued to the character-unlock node.

The earlier migration verification counted removed legacy calls and map queries but did not validate replacement quest inputs. Its successful controller-wrapper test also missed the defective constant handles. Those checks were insufficient; the earlier claim that the entire migration was ready for gameplay is superseded by this repair and its actual verification below.

## Repair and editing controls

- Restored 323 missing catalogue references in 75 audited Blueprints, including level scripts, sequence directors, dialogue conditions/events, NPCs and the controller. Recovery uses exact row identities from the existing migration registry. Valid references and the 24 dynamic inputs are preserved.
- Literal migrated inputs now use an explicit **Make Data Table Row Handle** node. Its **Data Table** is `DT_QuestCatalog`; **Row Name** selects the existing `Story_...` identity. This creates an actual Blueprint object reference to the catalogue. The migration writer uses this representation for future conversions.
- The first restart exposed a second problem: Mountain2's split member **Row Name** reloaded as `None`, although its table object and hidden original row literal remained. Mountain2 now uses the same explicit Make node as the other repaired calls. **Data Table** is `DT_QuestCatalog`; **Row Name** is `Story_MainQuests_AugustusGoesHomeQuestBp`. The existing Testing event and execution wires are preserved. Recovery accepts only the exact original parent identity and matching migration catalogue, then removes the fragile split representation.
- Quest content remains editable in `/Game/Reditus/Graphs/Story/Q_MainQuests_AugustusGoesHomeQuestBp` and the existing graph/catalogue workflow. No quest definition or notification behavior was changed to mask invalid references.

## Final verification

- Native graph audit: 227 Blueprints, including 14 level scripts and 71 sequence directors; 0 missing assets, 0 legacy calls/queries, **0 invalid quest references**, 323 validated constant inputs and 24 dynamic inputs.
- All 75 changed Blueprints compiled and were saved. The final comparison contains 0 removed nodes and 323 added handle nodes. Execution wiring and Mountain2's user Testing event are preserved. Four unlinked output-pin default strings in Mountain2 normalized from `None` to empty during compile/reload; these are recorded in `graph_comparison.json` and do not alter execution.
- A compiled-Blueprint regression starts the actual Augustus quest through ordinary and formerly split inputs, checks its Active state and correct Added notification, and verifies that repeated execution creates no duplicate quest/notice. Both `CompiledReferencesAndNotice` and the existing `RuntimeAndSave` regression passed after the final persistent build and fresh editor restart.
- The real saved Mountain2 `Testing` event changed the Augustus quest from Available to Active in PIE. Its actual **QUEST ADDED — Make It Home** banner was observed in the viewport.
- Mountain2's 547 actors, classes and transforms match the fresh baseline. DemoDialogueWidget, DT_QuestCatalog and DT_StoryQuestMigration are preserved. All four current save files were restored and SHA-256 verified from the fresh evening baseline. The controller includes 23 repaired quest references and the separately documented explore-travel readiness changes.
- UE's map-save pipeline also resaved associated built-data packages; no lighting build was requested. An earlier derived dirty testmap package created by read-only loading was discarded at shutdown; it had not been dirty in the user's baseline. The final reopened editor has no dirty project packages.
- Final VS2022 Development Editor / Win64 persistent build succeeded: 0 errors, 1 existing PaperZD/Niagara dependency warning. The fresh-editor audit confirms all 323 constant references valid. The two regressions passed with existing legacy type-mismatch load warnings; this is not a warning-free whole-project validation.
- Consolidated evidence: [DEC11_QUEST_REFERENCE_VERIFICATION.json](DEC11_QUEST_REFERENCE_VERIFICATION.json).

## Files and recovery

Editor implementation: `ReditusStoryQuestMigration.cpp`, `ReditusStoryQuestReferences.h/.cpp`, and `ReditusStoryQuestReferenceTests.cpp` in `Plugins/ReditusQuestNPC/Source/ReditusQuestNPCEditor/Private`.

Commands: `Reditus.RepairStoryQuestReferences` performs a preflight, backs up loaded graphs and disk packages, repairs only exact missing-table mappings, validates execution wires, compiles and saves each affected package. `Reditus.VerifyStoryMigration` now validates actual table/row pins as well as old calls/queries.

Initial user-state backup: `Saved/ReditusQuestReferences/Before_20261211_002850`. Repair disk/loaded-graph backups: `Saved/ReditusStoryMigration/20261211_004041/QuestReferences`; Mountain2 representation normalization: `Saved/ReditusStoryMigration/20261211_005811/QuestReferences`. The later `Saved/ReditusTravel/Before_20261211_220907` backup preserves the user's newer unsaved graphs and is the save baseline used for the final live checks. Never restore an older save backup over later user progress.

Reports/scripts: `Saved/Temp/ReditusQuestReferences/` and `Saved/Temp/ReditusTravel/`. Final persistent build log: `Saved/Logs/ExploreTravelFinalBuild.log`. Final restarted editor log: `Saved/Logs/ExploreTravelFinalEditor.log`.

This is a targeted migration-reference repair. It is not a full playthrough of all 45 quests or their level sequences, and unrelated existing project load/compiler warnings remain.
