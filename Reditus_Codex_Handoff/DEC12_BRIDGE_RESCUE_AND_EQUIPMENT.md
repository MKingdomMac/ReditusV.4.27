# Bridge rescue and live equipment refresh — 12 December 2026

The Augustus rescue and the weapon change in `AugustusAlmostDead` use the existing story sequences and editable Blueprint gameplay functions.

## Confirmed causes

- The old rescue check belonged to the legacy `OnUnitsTurnStarted` path and required the old Augustus class. Current ATB/character-ID units bypassed it. The Heremus rescue listener and sequence still existed, but two subsequent Caeser party calls had `CharacterID=None` and orphaned class pins.
- `WearEquipmentOnUnit` updated `PlayerUnitDataID` and computed equipment modifiers without refreshing an already spawned battle actor. Its ranged flag, attack animation, projectile, effects and equipment skill list therefore retained their previous values.
- Stopping ATB for the rescue cleared its registrations. The sequence resumes through `BP_BattleController.StartBattle`, whereas the original registration loop ran only in `InitBattle`. This let the resume fall back to the old turn flow.
- The sequence also attempted to remove/clear the old `battleUI` widgets when the current HUD did not supply that root.

The first equipment-refresh implementation called legacy `SetUnitStats`. Testing caught that ID-created actors do not fill its old class stat curves, which reduced their caps to 1. The saved version **2** uses the same `GetPlayerUnitStatsFromID` calculator as `InitializePlayerUnitID`. The failed intermediate version is superseded; do not restore it.

## Saved behavior and editing controls

`BP_JRPGPlayerController` now has **Equipment → Live Battle → RefreshLiveEquipmentForCharacter(CharacterID)**. Both equipment-modifier completion branches call it. It finds this controller's existing matching actors, updates derived stats using the ID calculator, rebuilds their normal character/equipment/learned battle skills, copies ranged/projectile/effect settings and selects the existing rifle animation when ranged. The non-ranged path restores the live unit class's default attack animation. It does not initialize a new unit, heal, refill MP, spend AMP or reset an ATB cycle. These remain editable Blueprint nodes.

Author the rifle in **DT_Equipment → JugarRifle**: `BattleSkillIDs` currently contains `FocusShot`; `IsRangedUnit` is true; `WeaponParticleEffect` is JugarRifle. Its currently authored `LegacyProjectileClass` is **BP_BazookaProjectile**. That choice was preserved. No new equipment table or replacement projectile system was introduced.

`BP_BattleController` has **Reditus → Story → Bridge Rescue → Bridge Rescue Health Fraction**, default **0.5**, shared by the old check and the ATB check. The existing `FirstBattleCutscene` flag arms the story. Native ATB checks an alive Augustus in the current encounter after the current action and its end effects finish, consumes the flag once, stops the clock and invokes the existing `AugustusWounded` dispatcher. It supports both character-ID and old class-based Augustus units.

**RegisterCurrentBattleATBUnits**, another editable controller function, now runs immediately before `StartATB` in `StartBattle`. It registers the current `AllUnits` roster and reapplies the existing EnemyPacing timing effect. Duplicate registration does not replace a running unit's cycle. Caeser consequently joins the restarted ATB roster after the rescue. The two Heremus party nodes now use `Caeser`; their obsolete class pins were removed.

`AugustusAlmostDead` keeps the user's equipment calls, manual animation loop, dialogue and timing. A validity branch skips only the three old HUD cleanup calls when `battleUI` is absent. The user's previously unsaved Augustus animation Blueprint and sequence were backed up and saved. Custom `DemoDialogueWidget` remains byte-identical.

## Verification and recovery

Detailed finishing results and limits are recorded in [DEC12_BRIDGE_EQUIPMENT_VERIFICATION.json](DEC12_BRIDGE_EQUIPMENT_VERIFICATION.json). The focused checks are `Reditus.Story.BridgeRescue.ThresholdAndActionHandoff` and `Reditus.Equipment.LiveBattleRefresh`. The equipment regression invokes the actual saved Blueprint inventory/equip functions with a real character-ID actor; it checks ranged/animation/skill changes, duplicate prevention, valid caps and live resource preservation. Its isolated world explicitly registers player zero for the existing skill Blueprint's player-controller lookup.

Live checks use the real Heremus `EnemyNPC11` / `BP_InteractionBattle3_2` encounter. The unrelated opening Ambush introduction is bypassed in the fixture; the rescue itself is played normally. Temporary solo Augustus, tutorial flags, HP, equipment and gauge settings are test setup, not saved balance changes. Existing patrol, collision-mobility, animation and source-control warnings are separate from these repairs.

The final replay held above the threshold at 56/110 HP, played the rescue at 55, added Caeser and restarted ATB with all three combatants. The actor **and its actual Augustus Pixel2D animation instance** selected rifle mode 2. Max HP/MP were 110/50. Sword → rifle and three repeated refreshes kept HP 110, MP 37, AMP and ATB tokens/gauges, while removing/restoring exactly one FocusShot. Both party gauges subsequently advanced; the encounter reference remained valid. The final play segment contained no Blueprint runtime errors.

The rescue runtime code passed a persistent VS2022 Development Editor / Win64 build. Subsequent editor helpers and tests compiled through Unreal Live Coding using the VS2022 toolchain. The equipment, resume and HUD-guard gameplay changes are saved Blueprint assets and do not require the installer console commands during play. No forced restart is needed to use those assets. No commit or push was made.

Fresh user-state backup: **Saved/ReditusBridgeEquipment/Before_20261212_110812**. It supersedes all older save-game baselines. Loaded graph/disk backups exist beside each patch under **Saved/ReditusBridgeEquipment**; finishing saves are backed up under `FinalSave_...`. Never restore December 11 or earlier saves over this progress. Verification scripts must release all Python world references before ending Play or loading a map. Use runtime property assignment or gameplay setters for PIE fixtures: `set_editor_property` notifications on a live Blueprint component can reconstruct its owner and erase runtime context.

Editor-only repair helpers: `Reditus.RepairLiveEquipment`, `Reditus.RepairBridgeResume`, `Reditus.GuardBridgeLegacyHUD` and `Reditus.RepairBridgeRescue`. Repeat installation is checked for unchanged asset hashes. The first three helpers live in `ReditusLiveEquipmentRepair.cpp` / `ReditusBridgeResumeRepair.cpp`; the rescue runtime is in `ATB/ReditusFirstBattleRescue.cpp`. These focused repairs do not mark the historical project backlog complete.
