# Elite aura outline correction — 10 December 2026

Corrected two flaws in the first aura: the generated texture connection selected output 4 without its alpha mask, so RGB data drove opacity; scaling a duplicate sprite also produced an uneven silhouette rather than a contour.

The replacement samples alpha explicitly, expands the opaque contour and adds a softer outer glow. Every sample is bounded to the active atlas frame. A padded transient PaperSprite quad preserves the source pivot and UV mapping, including rotated frames, and leaves room beyond tight render geometry. It follows the source frame and transform at unit scale; brightness pulses instead of resizing the sprite. Frame geometry is cached. The original sprite material/collision/stats stay intact.

Edit **EnemyNPC → ReditusEliteAura → Outline Width (pixels) / Glow Width (pixels)**, alongside Aura Color, Brightness, Opacity and pulse controls. Is Elite remains on the actor/class/definition. AuraScale remains an advanced compatibility width multiplier. The updated M_EliteAura is saved; the installer upgrades it to version 2 and retains a backup.

VS2022 Development Editor / Win64 build passed. Four focused enemy tests passed after a test-only Live Coding refinement, including padded geometry, rotated UV mapping, cache reuse, width edits and no duplicate source animation. PIE visual checks on EnemyNPC3 showed a contour without stripes, including a mirrored sprite and explicit playback-frame steps through the actual Pixel2D component. The preview temporarily disabled depth of field for close inspection, then restored it. The 77 editor actors/transforms/elite flags and protected map/table/dialogue hashes match the fresh checkpoint; all four save files match it after testing.

Evidence: **Saved/Temp/ReditusAuraOutline/verification.json**, **Automation/index.json**, **play_check.json**. Fresh user-work/save backup: **Saved/ReditusAuraOutline/BeforeRestart_20261210_014752**. This includes the user's saved BP_DeathBoar Fire/Absorb phase edit. Older save backups must not overwrite later progress. All source changes, including the Live Coding test refinement, are captured by the final persistent build in Saved/Logs/EscapePresentationFinalBuild.log.

Subsequent work completed and saved: [phase recovery/notifications/charged skills](DEC10_PHASE_RECOVERY.md) and [escape timing/blue runner](DEC10_ESCAPE_PRESENTATION.md).
