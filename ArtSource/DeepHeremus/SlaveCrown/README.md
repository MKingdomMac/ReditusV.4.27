# Slave Crown Rediit

## Exploration

Place the standard `EnemyNPC` from `/Game/OverworldBlueprints/NPCs/MovingEnemyNpc`. Set its patrol path and battle scene on the level instance. For this walker, select **PaperZDAnimation → Anim Instance Class → ABP_SlaveCrownRediitExplore**. The shared **Render Component** points to the existing **Pixel2D** flipbook component. Leave **Pixel2D → Sprite Anim Instance** empty when PaperZD controls playback.

Open `ABP_SlaveCrownRediitExplore` in `/Game/TurnBasedJRPGTemplate/Animations/2DAnimations/OverworldAnimSources/EnemyUnits/DeepHeremus/SlaveCrownRediit`. **On Init** reads `PlayerDirectionOnSpawn` from the owning EnemyNPC. **On Tick** reads the pawn's velocity and sets the animation's own `IsMoving` and `Direction` variables. The NPC's patrol and chase tasks can move it without setting animation flags.

With the Deep Heremus camera, positive X moves right and positive Y moves toward the camera. Diagonal travel uses the stronger axis, with Y winning a tie. At a horizontal speed of 1 cm/s or less, the walker idles facing its last direction. Vertical movement alone never starts a walk cycle.

| Direction | Facing | Walk | Idle |
| --- | --- | --- | --- |
| 0 | Front | AZ_Crown_FrontWalk | AZ_Crown_FrontIdle |
| 1 | Back | AZ_Crown_BackWalk | AZ_Crown_BackIdle |
| 2 | Left | AZ_Crown_LeftWalk | AZ_Crown_LeftIdle |
| 3 | Right | AZ_Crown_RightWalk | AZ_Crown_RightIdle |

For an NPC that uses Pixel 2D animation, leave **PaperZDAnimation → Anim Instance Class** empty and keep the existing **Pixel2D → Sprite Anim Instance**. This preserves its current artwork and animation logic.

The 42 original walkers in Deep Heremus keep their actor identities and patrols. The yard lookout `EnemyNPC1_2` uses the [Last Span highway scene](../HighwayStage/README.md). The original overworld animation asset remains available for other maps.

## Battle

To use the foot soldier in an encounter, add an entry under **Table Enemy Spawns** on the EnemyNPC and select **DT_Enemies → SlaveCrownRediit**. Choose the level there. The **Is Ranged Unit** checkbox on the `SlaveCrownRediit` row is enabled. It controls combat independently of the exploration animation. The legacy `SlaveCrownUnitBazooka` entry and the motorcycle riders are separate enemies.

In the Content Browser, open `/Game/TurnBasedJRPGTemplate/Animations/2DAnimations/BattleAnimSources/EnemyUnits/DeepHeremus/SlaveCrownRediit`. The PaperZD Blueprint `ABP_SlaveCrownRediit` stores its owning `BP_UnitBase` on **On Init**. The state machine reads the battle variables directly from that unit.

| Unit variable | PaperZD sequence | What plays |
| --- | --- | --- |
| At rest | Idle | Looping idle |
| `isMovingForward` or `StepForward` | Advance | Eight-frame run at 20 fps while advancing to firing range |
| `RangedAttack` | Shoot | One attack with the BackBlast notify at 0.30 seconds |
| `E_EnemySkillsAttackAnimations` set to `Throw` | Skill | The shooting artwork on a separate sequence with no attack notify |
| `IsHit` | Hit | Hit reaction |
| `Staggered` or `isStun` | Staggered | First idle frame held still |
| `IsDefending` | Guard | Same still pose, with its own sequence |
| `IsDead?` | Die | All 11 frames. The Collapse notify calls `OnDied` on the final frame. |

The battle flipbooks are in `/Game/Flipbooks/EnemyNpcFlipbooks/SideViewBattler/DeepHeremus/SlaveCrownBazooka`. The PaperZD sequence `AZ_SlaveCrownRediitAdvance` uses `Run/F_SlaveCultistRun`. Edit [the layered Aseprite source](Run/SlaveCultistRun.aseprite) and export eight 128 × 128 frames in one horizontal strip to [SlaveCultistRun.png](Run/SlaveCultistRun.png).

The only assigned action is a regular ranged attack using `DT_Projectiles → BP_BazookaProjectile`. The unit advances to the target's `RangedAttackerLocation`, fires once and returns to formation.

The Last Span encounter faces the opposite direction from Rose Viaduct. For stages tagged `SkyroadStage`, the ATB component turns outward-facing attack markers toward the opposing side when the fight starts or a unit joins. The starting slots and the distances set on each target remain unchanged.

To give this enemy a special skill later, add the skill to the enemy row and have its battle logic set `E_EnemySkillsAttackAnimations` to `Throw` during the action, then reset it to `NoSkill`. Replace the flipbook on `AZ_SlaveCrownRediitSkill` to change only that animation. Keep damage and projectile spawning in the battle logic so the attack lands once.
