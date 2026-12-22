# Spider Boss

Choose `SpiderBoss` in `DT_Enemies` for a **Table Enemy Spawns** slot. Leave the corresponding legacy class empty. The table uses the game's shared enemy actor and the PaperZD animation Blueprint `ABP_SpiderBoss` in `BattleAnimSources/EnemyUnits/DeepHeremus/SpiderBoss`. Edit the relative weights under `DT_Enemies → SpiderBoss → Skills`.

| Skill handle | Target | Weight |
| --- | --- | ---: |
| Empty (normal attack) | Bite, sting and slam against one target | 0.50 |
| `DT_Skills.PoisonBall` | One target | 0.30 |
| `DT_Skills.EarthSlam` | All opposing combatants | 0.20 |

Silkweaver's `Webbing` skill and Broodling's `BroodlingPoisonBall` have their own rows. See [Cave Spiders](../CaveSpiders/README.md) for their weights and effects.

The initial 640 HP is four times Aranea's starting HP. The rest of the starting stats, poison immunity, rewards and drops use Aranea as a placeholder. The encounter is available for placement. The level's existing patrols and small spiders keep their original sprites.

## Art

The six 128 × 128 files in `Original/` are the source Aseprite animations. `SpiderBoss.aseprite` holds 67 frames at 256 × 256. The fifth layer adds the glint and extended stinger. `SpiderBossSlam.aseprite` holds the jump on a 384 × 576 transparent canvas. It uses the same pixel density and a centered pivot. The extra space accommodates the jump without moving the collision or the camera.

| Tag | Source frames | FPS | Use |
| --- | ---: | ---: | --- |
| Idle | 8 | 8 | Two cycles in the idle flipbook |
| Walk | 8 | 20 | Four cycles in the walking flipbook |
| Attack | 32 | 20 | Bite, recoil, hold and sting |
| Slam | 28 | 20 | Coil, leap, hang, land and recover |
| Cast | 20 | 20 | Charge at the stinger and release Poison Ball |
| Hit | 10 | 13 | Recoil |
| Dies | 9 | 10 | Collapse |

## Battle reactions

The normal idle loops. While the unit is staggered, `AZ_SpiderBossStaggered` holds the first idle drawing. A hit interrupts this pose with the recoil animation. The pose returns if the unit is still staggered when the recoil ends.

## Battle timing

`F_SpiderBossAttack` plays the 32 Attack keys followed by the 28 Slam keys in one normal attack. `F_SpiderBossSlam` is also available for preview. Open `AS_SpiderBoss` and select `AZ_SpiderBossAttack` to adjust PaperZD notifies. Frame numbers below start at 1.

| Notify | Frame | Time at 1× | Action |
| --- | ---: | ---: | --- |
| Bite | 8 | 0.35 s | Jaw contact |
| Sting | 26 | 1.25 s | Stinger reaches the target after a 0.35 s hold |
| Slam | 53 | 2.60 s | First grounded pose after the jump |
| Play Particle Effect | 53 | 2.60 s | One burst of `P_DH_SpiderLanding` on the second track |

Each contact runs `ABP_SpiderBoss → UnitBase.HeremusMelee → BattleController.Notify Do Damage` once. All three roll ordinary melee damage against the same target. This can deal roughly three times the previous damage if the player misses all three blocks. The burst is cosmetic and can be edited separately. `SpiderBoss.gif` previews the melee animation without particles. `PoisonBall.gif` previews the cast with a simulated trail. In battle, the projectile aims at the actual target. The `Collapse` notify on `AZ_SpiderBossDies` still calls `On Died` at 0.86 seconds.

The controller samples the current flipbook length as it starts a melee attack. For this boss the walk lasts 1.6 seconds and idle lasts 2 seconds. That gives the three-second attack room to finish before the shared 1.5-second return delay expires. The return transition exits after one walk cycle. Recheck return timing if changing those lengths. The sprite offset in the enemy table is 44 units.

## Earth Slam

`DT_Skills.EarthSlam` is an offensive physical Earth skill with a 1.35 damage multiplier, no projectile, no status effect and no MP cost. It uses the battle skill's targeting rules, including confusion, and resolves damage and elemental affinity for each eligible target individually.

`F_SpiderBossEarthSlam` reuses the 28 drawings from `SpiderBossSlam.aseprite`. The separate timing gives the boss a longer crouch and hang, then a quick drop. The first grounded pose is drawing 21 at 1.20 seconds. The flipbook lasts 1.70 seconds. The original three-hit attack has its own timing.

The spider leaps to the center of the targeted formation, hangs over it, then drops. The skill chooses the group once before takeoff, including any redirection from confusion. A target that falls or is swallowed during the jump is skipped at impact. Only the PaperZD sprite moves. It hops back to its original spot after landing, and an interrupted jump restores that position. The single-target combo keeps its own movement.

Open `AZ_SpiderBossEarthSlam` to edit the landing. Keep the `LandEarthSlam` notify and the particle tracks for `P_DH_EarthSlamFracture` and `P_Warrior_Earth_Slam` aligned on the first grounded pose. One notify resolves the hit for the group. A timed block covers the party.

Both particle tracks use the sprite's local foot position (40, 0, −110). Leave Attached off so the effects stay on the floor during recovery. The fracture uses a copy of `P_Warrior_EarthCrack` with the large rock meshes removed to keep the side camera clear. The regular combo still uses its smaller landing burst.

## Poison Ball

The skill hits one target for Earth damage. It costs 0 MP, uses the Earth icon, and has a damage multiplier of 1.0. It is set to always hit, so the player can time a block without an extra evasion roll. Tune travel speed in `DT_Projectiles.PoisonBall` (900 Unreal units per second). The shared `BP_TableProjectile` uses the flight and burst particles in `/Game/Art/DeepHeremus/SilkHollow`. The 32 × 32 sprite comes from `PoisonBall.aseprite`.

`SpiderBossCast.aseprite` holds the 20-frame cast. The ranged flag selects the cast in the PaperZD idle state. The `ReleasePoisonBall` notify on `AZ_SpiderBossCast` fires on frame 14 at 0.65 s. Adjust the local offset on Release Table Projectile if the stinger moves. Damage and status are resolved at contact. The separate `DT_Buffs.PoisonBall` row uses the normal poison effect with a 100% base chance and **Prevented by Block** enabled. Poison resistance and immunity still apply.

## Editing

Edit the layered masters in Aseprite. From this directory export the melee preview, sheets, cast, and orb. Save manual edits before exporting.

```
aseprite -b --script Export.lua
aseprite -b --script ExportCast.lua
aseprite -b --script PreviewCast.lua
```

Keep filtering on nearest, the pivot centered, and one pixel per Unreal unit. Reimport the edited texture under `/Game/Flipbooks/EnemyNpcFlipbooks/SideViewBattler/DeepHeremus/SpiderBoss`. The Slam sheet has 14 columns and 2 rows. All other sheets use a single row without trimming or padding. Reimport the orb in `/Game/Art/DeepHeremus/SilkHollow`.

To regenerate the masters from the original source files, create an empty `output` folder and run these commands from here. Regenerating into a separate directory preserves manual edits.

```
aseprite -b --script-param source=Original --script-param root=output --script SpiderBoss.lua
aseprite -b --script-param root=output --script Slam.lua
aseprite -b --script-param root=output --script Export.lua
aseprite -b --script-param root=output --script Cast.lua
aseprite -b --script-param root=output --script ExportCast.lua
```

