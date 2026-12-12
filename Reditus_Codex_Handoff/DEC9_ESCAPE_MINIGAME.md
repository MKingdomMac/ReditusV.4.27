# Run escape minigame — 9 December 2026

Run now commits one native ATB action instead of opening the old Yes/No dialogue and rolling `fleeChance`. After the current action finishes, the shared HUD shows a timing bar. Hold/release **Space** or the controller's **bottom face button** inside the random zone, then answer one flashing direction with **WASD** or the **left joystick**. A successful attempt calls the encounter's existing `Flee` event and its normal return-to-exploration cleanup. Existing `Can'tFlee` restrictions still apply.

The original failure route used the legacy controller's random-roll/info-dialogue path. The replacement acknowledges its exact ATB action token on either outcome. A failure therefore reaches normal CycleEnd/refill instead of waiting for that dialogue to finish a native action. The old route is retained behind the optional Enabled setting; its old failure behavior is not separately repaired.

## Editing controls

Open **BP_BattleController**, select **ReditusBattleHUDPresenter**, then expand **Battle HUD → Escape → Escape Settings**. These are ordinary editable Blueprint component defaults/instance properties, also writable from Blueprint at runtime. Settings are copied when Run is committed; edits apply to the next attempt.

| Control | Default |
|---|---|
| Enabled | true; false uses the legacy Run flow |
| Keyboard Hold Key | SpaceBar |
| Gamepad Hold Key | Gamepad Face Button Bottom |
| Keyboard Up / Right / Down / Left | W / D / S / A |
| Bar Fill Seconds | 2 real seconds |
| Hold Start Timeout Seconds | 3 real seconds |
| Success Zone Percent | 18% |
| Minimum / Maximum Zone Start Percent | 20% / 70%, randomized once per attempt |
| Direction Response Seconds | 0.85 real seconds |
| Failure Penalty Seconds | 10 battle seconds, following battle speed and pause |
| Stick Trigger / Neutral Threshold | 0.65 / 0.25 |
| Stick Cardinal Dominance | 0.15; ignores ambiguous diagonals |
| Prompt Flash Seconds / Dim Opacity | 0.12 / 0.3 |
| Panel Width / Screen Vertical Anchor | 660 / 0.42 |
| Bar Height / Prompt Font Size | 32 / 38 |
| Success Zone Color | editable gold |

The challenge holds the ATB lane and rolling HP while awaiting input. Timing is independent of battle speed, and focus loss/game pause stops the challenge timer. Recovery runs in the normal battle clock: player gauges and queued preparation are held, party commands and block/parry inputs are suppressed, and enemies continue. Existing defensive input flags are cleared. Previously queued allied actions retain their tokens and resume afterward. Recovery expiry splits the frame at the exact boundary. Battle exit resets the hold and recovery.

Keyboard repeats and directions held before the prompt cannot win it. The left stick must be neutral before a fresh cardinal flick. Analog stick input owns the controller prompt; duplicate digital stick events are consumed. Escape input does not replace ordinary Space/block or bottom-button behavior outside the challenge/recovery. Pause and battle-speed controls remain available.

## Files

- `UI/ReditusEscapeTypes.h`: editable settings, view, and timing state machine.
- `UI/ReditusBattleHUDEscape.cpp`: Run submission, token ownership, result/input routing and cleanup.
- `UI/ReditusBattleHUDEscapeWidget.cpp`: shared UMG overlay and early input observation.
- Existing HUD presenter/widget headers and cpp: integration points only.
- `ATB/ReditusATBComponent.h/.cpp`: custom Run dispatch, scoped clock hold and party recovery.
- `ATB/ReditusRollingHPComponent.cpp`: observes the scoped challenge pause.
- `Private/Tests/ReditusEscapeTests.cpp`: timing/input and real combat-class integration checks.

Paths above are relative to `Source/Chapter1Reditus`. No content asset or Blueprint function was replaced for this objective.

## Verification and limits

VS2022 Development Editor / Win64 builds passed, including the final persistent build in `Saved/Logs/Dec9EscapeFinalBuild.log`. A focused Live Coding patch also passed. `Reditus.Escape.TimingAndInputs` and `Reditus.Escape.ActionHandoffAndRecovery` passed. Coverage includes in/out-of-zone release, timeout, all four correct directions, wrong directions, immutable results, held-key rejection, bottom-button defaults, stick neutral/repeat handling, a Run queued behind an enemy, exact-token completion, preserved external pause, queued allies, recovery expiry and battle-exit reset.

Live testmap play verified the actual R shortcut, Space early-release failure, visible recovery, runner returning to Filling, all live party members locked throughout recovery, an enemy attack during recovery, command availability returning, and a second Run. The sampled recovery lasted 10.03 seconds at 1x. A bottom-face-button hold/release reached the correct left-stick direction display. A correct keyboard direction then completed the shared success route; battle ended, ATB stopped, recovery cleared, currentBattle cleared and the overworld pawn became the view target.

A physical controller has **not** been tested. Analog left-stick handling is covered by the native integration test. The live prompt was paused for visual inspection and the live start timeout temporarily extended to 30 seconds; saved defaults remain 0.85/3 seconds. Unpaused timing/timeout rules passed the native tests. Existing serialization, material, quest-catalog, patrol and animation warnings remain; this is not a clean-project claim. Two discarded fixture attempts edited an owned settings struct through Python editor notifications and reconstructed the live controller; the valid attempt used a detached copy and Never notifications. Do not use the discarded fixture errors as production failures.

All **77 current user-placed testmap actors/transforms** and protected asset hashes matched the fresh baseline, including the user's newer Battle Scene placement. DemoDialogueWidget retained SHA256 `A1A313F9A5F664CF80C3D46FE5C61D41A6565C23AA3646036E0EF967728DD04C`. Four saves were restored/hash-verified against `Saved/Temp/ReditusEscape/save_baseline.json` (18:07 IST); `save_restoration.json` records the result and a reversible after-play copy. This supersedes older save-restoration references. Never restore an older baseline over later user progress.

Source backups: `Saved/ReditusEscape/Before_20261209_175323`. Detailed evidence: [DEC9_ESCAPE_MINIGAME_VERIFICATION.json](DEC9_ESCAPE_MINIGAME_VERIFICATION.json). The larger unrelated backlog is not marked complete.
