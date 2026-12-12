# 8 December 2026: confirmed-action AMP camera and UI follow-ups

This checkpoint supersedes the AMP activation/orbit behavior in DEC8_AMP_REFINEMENT.md. The latest user request reserves camera movement for confirmed level-three combat actions. The main project is built and saved. Evidence: DEC8_ACTION_CAMERA_VERIFICATION.json.

Final reload and cleanup completed after midnight on 9 December. A second normal EnemyNPC5 encounter spawned a Death Boar without its battleController and never advanced its turn. This reproduced the spawn initialization limitation without the earlier Gamacia fixture; it produced no action to evaluate. The submitted enemy action camera/spend check below remains valid. The fresh final four-save backup is Saved/Temp/ReditusDec8/action_valid_enemy_save_backup.json; its saves were restored and verified after that check.

## AMP camera

The previous presenter drove its orbit from AMP presentation strength, so menu adjustments could move the camera. The camera now has a separate action state. The shared ATB dispatcher starts its lead-in after action and target validation, immediately before dispatch to the existing Attack/Skill/Overdrive adapter. It uses the saved action's committed AMP before spending/resetting it.

Only AMP 3 Attack, Skill and Overdrive qualify. Hack negotiation, items, defend, menus, skill previews and target selection do not start an orbit. Environmental dimming, light changes, Cascade brightness/scale, bloom, audio and AMP animations retain their existing paths. Player actions use the existing positive direction; enemy actions use the negative direction. An action token owns one eased lead-in, held angle and return. Multi-hit/AoE callbacks cannot restart it, and a new cinematic waits for the previous return. Losing the battle view releases gameplay and restores presentation without replaying that token.

Editing controls: BP_BattleController's inherited ReditusAmpPresentation component exposes AMP Presentation -> Camera: OrbitDegrees (22), OrbitSeconds (2.2), CameraReturnSeconds (0.85), CameraPushIn and FaceBattleSprites. Lighting, Particles and Blending remain separate editable categories. No per-skill camera nodes need adding. The shared gate is DispatchActionWhenReady in ReditusATBComponent.cpp; eligibility is centralized in ReditusAmpPresentationComponent::IsCinematicAction.

Main-editor player check: Q/Tab AMP changes through tiers 0-3, skill preview and target selection recorded zero orbit across 1,826 adjustment/preview/target samples while environmental strength reached 1. Normal Fire3 confirmation dispatched once with committed AMP 3 at +21.999 degrees, reached +22 and restored the exact original camera position/rotation. The whole recording has 4,919 samples.

Main-editor enemy check: one confirmed AMP 3 Attack used the same dispatcher, reached -22 degrees, dispatched once and returned exactly to default. Three AMP were consumed once. The legacy adapter intentionally receives zero committed AMP after native enemy scaling/spending, preventing double spending. The test-map fallback Gamacia Knight has authored Speed 0 and a missing battleController reference, so this check used temporary runtime speed 20 and explicit confirmed submission. Its legacy attack reported the missing reference. This verifies the camera and AMP transaction; a valid encounter still needs a clean normal-AI enemy combat check. No enemy defaults or balance were saved by the fixture.

## Highest enemy level label

The label previously formatted the encounter's minimum/maximum range. It now displays the highest configured level as one label. All five placed test-map NPCs had exactly one ReditusEnemyLevel component; mixed-level EnemyNPC4 displayed Lv. 3. The other four displayed Lv. 1. Encounter definitions and the user's current RearApproachRange of 90 were preserved.

Editing controls remain on EnemyNPC's ReditusOverworldEncounter component for appearance/offset and on the existing encounter spawn definitions for levels. GetEncounterLevel supplies the displayed maximum; the range getter remains available to other callers.

## Core inventory and installation preview

The installer already consumed the inventory item once. The stale row remained visible until the installation notice's normal refresh callback. The passive core UI watcher now refreshes quantity and collapses/disables a spent core row immediately, and disables its stale Use action. It does not change inventory or duplicate the installer transaction. The normal callback still owns list rebuilding and focus.

The full nine-element core profile appears in inventory details. The selected recipient's Current/After comparison appears above the party picker and updates when changing recipients. Missing elements are Normal; replacing a core displays lost protection and weaknesses as well as gains. The preview reads the same legacy class CoreAffinity that installation actually applies. See DEC8_CORE_PREVIEW.md for the hidden-panel cause and editing controls.

Live normal-controls check: BucketofBoltsCore changed from quantity 1 to absent, Airloft's affinity changed to Lightning=Weak and Water=Weak, and the spent row disappeared behind the New Core Installed notice before dismissing it. All other item counts, HP/MP, party/reserve membership and order stayed unchanged. E confirmation and notice dismissal worked. Earlier two-core testing also covered recipient switching, cancellation and replacement.

## Red rear-ambush contact cue

The old cue waited for the battle camera/ATB presentation. It now starts in the rear-contact path before the existing Ambushed/StartBattle transition; duplicate entry checks for the same active contact do not restart it. The ordinary legacy rear-overlap hook calls the same cue. It fades independently of battle-camera eligibility and does not replay when the battle view arrives.

BP_FadeBattleTransition captures the scene and displays BP_FadeTransitionUI in the viewport. That image/fade can cover a world post-process tint and point light. A transient red Slate tint now sits above the transition, ignores input and uses the same AmbushColor, AmbushTintStrength and AmbushCueSeconds. The world light and post-process remain. Cleanup removes only this tint, including on EndPlay. No transition Blueprint or camera-fade timing was changed.

Editing controls: the inherited presenter -> Ambush Cue category exposes EnableAmbushCue, AmbushCueSeconds (0.65), AmbushTintStrength (0.45), AmbushColor, AmbushLightIntensity and AmbushLightRadius. Rear approach geometry remains on the overworld encounter component.

Live timing recorded the first cue on BP_OdinCharacter about one game second before BP_Camera2. The post-overlay recording gave 0.970 seconds of lead, zero cue at the battle camera switch and no restart. The tint was visibly red over the otherwise black transition in a paused contact frame; after resuming it cleared normally. The pause and enemy repositioning existed only in the test world.

## Builds, checks and saved state

Affected source: Presentation/ReditusAmpPresentationComponent.h/.cpp and ReditusAmpPresentationRules.h; ATB/ReditusATBComponent.cpp; Overworld/ReditusOverworldEncounterComponent.cpp; UI/ReditusCorePreview.h/.cpp and ReditusPauseMenuStyle.cpp; Private/Tests/ReditusAmpPresentationTests.cpp and ReditusCorePreviewTests.cpp; Chapter1ReditusEditor.Target.cs. These paths are under Source/Chapter1Reditus except the editor target under Source. No Blueprint asset was rewritten for these latest follow-ups.

- VS2022 Development Editor / Win64 persistent main build passed: Saved/Logs/Dec8ActionFinalMainBuild.log. The contact refinement also applied through runtime Live Coding, compiling only ReditusAmpPresentationComponent.cpp, with no unity or generated class registration input. The consistent non-unity editor target prevents the earlier AMyCharacter re-registration failure.
- The final isolated build passed. All five focused regressions passed with zero test warnings/errors: AmpConfirmedActionCamera, RearContactCue, CoreAffinityPreview, CoreInstallation and Confusion.ControlAndActions. Report: Saved/Temp/ReditusDec6/Verification_20261206_050311/Saved/Tests/Dec8ContactOverlay/index.json.
- Save All succeeded. testmap has the same 70 actors, no additions/removals/transform changes and no dirty map/content packages. All five protected UI/dialogue/enemy/map hashes match the fresh baseline. DemoDialogueWidget remains editable and byte-identical. Legacy projectile classes and Cascade assets were preserved.
- All four save files were restored byte-for-byte from the fresh BeforeValidEnemy backup. Manifest: Saved/Temp/ReditusDec8/action_valid_enemy_save_backup.json. Test-modified saves were archived beside it; do not restore older historical backups over current progress. The preceding BeforeAmbush backup has the same four baseline hashes.

The normal editor was reopened on testmap after the persistent build. Existing empty spawn/patrol data, PaperZD, Rolly animation, asset serialization and quest-catalogue warnings remain separate from the passing tests. No full cook/package/network check was run. The combined battle-area/camera/spawn rig is still queued, as are the older main-project elite/projectile/quicksand asset installation and live encounter checks. The larger assignment is not complete.
