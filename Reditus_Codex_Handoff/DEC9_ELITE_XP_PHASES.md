# Enemy phases, elite aura and level experience — 9 December 2026

The user's correction is authoritative: **phases are available to every enemy. Is Elite is not a phase requirement.** Elite identification supplies the roaming red aura; enemy stats, weaknesses and base rewards remain authored by the designer. No new enemy data table or automatic elite stat/XP bonus was added.

## Phase check and repair

The existing native phase component held a phase cursor and broadcast an event, but it was absent from the shared enemy Blueprint, did not observe combat, and did not apply its current affinity/skill state to the enemy's actual combat maps. The runtime is now installed on BP_EnemyUnitBase and inherited by its children. Successful table initialization seeds it from the existing enemy definition. Class-based spawning initializes it from the actual unit's authored properties.

HP and stagger state are observed during active combat. Turn triggers run at the native ATB cycle-start completion, before OnUnitReady selects an action; the legacy StartTurn event has a separate hook that skips native ATB turns. HP/stagger state is also refreshed before turn selection. Paused combat and the escape challenge hold do not advance observation. Initialization resets phase/turn/stagger counters, and repeated notifications do not repeat a terminal phase or a held stagger.

Phase entry updates the actual **Element Affinity**, **Enemy Skill Weights by ID** and **skills** properties, then broadcasts **OnPhaseChanged**. A shared phase selector handles Add/Replace pools containing both table IDs and legacy skill classes, applies existing AI rules, checks MP, and uses the existing action execution paths. An unaffordable pool falls back to a normal attack. Unmodified skill pools retain the existing selectors. A valid phase AIProfileID overrides the base profile through ReditusEnemyCombatAIComponent.

### Designer controls

| Authoring path | Control |
| --- | --- |
| Table enemy | Existing **DT_Enemies → selected row → Phases** |
| Class enemy | Enemy Blueprint → inherited **ReditusEnemyPhases** component → **Phases** |
| Automatic trigger | HP Below Percent, After Stagger, Stagger Count At Least, or Turn Number At Least; edit Trigger Value |
| Weakness change | **Element Affinity Override**: a nonempty map replaces the current map; missing elements use Normal |
| Attack change | **Skill Mode** Keep Current / Replace / Add, with weighted Skills entries |
| Scripted transition | Trigger Custom Phase with a matching Phase ID, or Force Next Phase |
| Additional visual/script logic | Bind the editable Blueprint **OnPhaseChanged** event |

The 28 existing table rows contain a blank **None / Manual** phase entry, with no changes configured. Edit that first entry to make an automatic phase; adding an automatic entry behind an untriggered manual entry will wait for the manual transition. Phases run in array order. Nonempty row Phases take priority over class-component Phases; an empty row array allows the class configuration. No new balance changes were assigned to existing enemies.

Example: change the first entry's Trigger to HP Below Percent and Trigger Value to 50; set Fire to Resist in Element Affinity Override and choose Replace with the desired Skill IDs. It enters at 50% HP or lower, whether Is Elite is true or false.

SpecialBehaviorClass remains phase state for Blueprint extension logic; it does not automatically spawn a behavior actor. Use OnPhaseChanged for extra behavior, visuals or audio.

## Elite aura check and installation

The earlier Dec6 source/isolated verification had not installed its component/material in the main project. Installed and saved the component on EnemyNPC and created **/Game/Reditus/Overworld/M_EliteAura**. The aura follows the source Pixel2D flipbook/frame using one transient enlarged red silhouette; it preserves the original sprite material, collision and stats.

| Control | Location / meaning |
| --- | --- |
| **Is Elite** on a roaming actor | EnemyNPC Details → Elite Enemy; explicit aura override |
| **Is Elite** for a class | Enemy unit Blueprint Class Defaults → Enemy / Elite |
| **Is Elite** for a definition | DT_Enemies → Identity |
| Appearance | EnemyNPC → ReditusEliteAura: Aura Color, Scale, Brightness, Opacity and pulse controls |
| Advanced compatibility override | Component **Force Elite Aura** |

The roaming NPC detects elite entries from its configured table-row handles or legacy class list, including the row's legacy class default. It falls back to the referenced battle's lists only when the NPC has no configured list. Ineligible nonpositive-weight legacy entries do not make an encounter elite. Unchecking the actor override still allows an elite definition/class to supply the aura. All existing saved flags remain false until the designer selects an elite.

## Experience check and editable calculation

The fresh Blueprint audit corrected the initial flat-XP assumption: both class and table spawning already used **base reward × level**. Replaced those two hard-coded multiplications with one shared configurable calculation, without applying level scaling twice.

On BP_BattleBase and its inherited manual/dynamic/Battle Scene actors, edit **Rewards → Experience → ScaleEnemyXPByLevel / XPPerLevelGrowth**.

`XP = round(BaseXP × (1 + Growth × (max(Level, 1) − 1)))`

The default **Growth = 1.0** preserves existing base × level rewards. A value of **0.15** gives 15% extra base XP per level above one; base 100 at level 5 becomes 160. Disabling scaling uses the authored base reward. Encounter totals saturate safely instead of overflowing. Elite flags add no XP multiplier.

Existing spawning level controls remain: table spawn entries have **Level**; the legacy class spawn entries use their existing level/range configuration. The overhead label's display override does not change combat level or rewards.

## Saved assets and source

Saved EnemyNPC, BP_EnemyUnitBase, BP_BattleBase, DT_Enemies and M_EliteAura. The existing testmap was checkpointed after inherited-component reconstruction; all 77 actor identities and transforms match the saved starting layout. Enemy row data matches before/after saving and persistent reload, apart from the newly available false elite field. Custom DemoDialogueWidget is byte-identical. Legacy projectile/Cascade assets were not edited.

Runtime source: Data/ReditusEnemyDefinition.h; ReditusEnemyRuntimeLibrary; ReditusEnemyPhaseComponent, ReditusEnemyPhaseRuntime and ReditusEnemyPhaseSkills; Overworld/ReditusEliteAuraComponent; the ATB cycle hook; and ReditusEnemyCombatAIComponent. Focused editor installation lives in ReditusEliteAuraInstall.cpp and ReditusEnemyRuntimeInstall.cpp. Installers back up affected assets and are repeatable without duplicate hooks/components or changes to saved settings.

Initial backup: **Saved/ReditusEliteXP/Before_20261209_205006**. The fresh save baseline is **Saved/Temp/ReditusEliteXP/save_baseline.json**; older chat backups must not overwrite newer user progress.

## Verification

Final results and remaining limits are recorded in [DEC9_ELITE_XP_PHASES_VERIFICATION.json](DEC9_ELITE_XP_PHASES_VERIFICATION.json).
