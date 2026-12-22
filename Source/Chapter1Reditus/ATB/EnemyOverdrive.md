# Enemy Overdrive

Open **BP_MacyEnemyUnit** in **TurnBasedJRPGTemplate / Blueprints / Units / EnemyUnits / BanditCaveEnemyUnits**. Select **EnemyOverdrive** in the Components panel. If you see Class Defaults alone, click **Open Full Blueprint Editor**.

| Setting | What it controls |
| --- | --- |
| Skill ID | The enemy skill row in DT_Skills. Macy uses `MacyOverdrive`, displayed as Crossbow Frenzy. |
| AMP Cost | How many earned points to wait for and commit on execution. Macy uses 1. |
| Use When Ready | Automatically choose the skill when the gauge is full, enough AMP is available, and the enemy is free to attack. |
| Charge From Damage | Gain charge when HP decreases. Healing does not grant points. |
| Damage To Fill Percent | 0 keeps the unit's original scaling. Set 40 for a full gauge after losing 40% of max HP in total. Healing between hits does not undo progress. Macy’s original scaling gives 33 points per 20% of maximum HP lost on an ordinary hit. |
| Ready Effect | Cascade burst attached at StatusSocket on the Pixel2D sprite when the gauge becomes full. Clearing the override uses the standard burst. |

## Separate AMP costs for attacks and skills

On **BP_MacyEnemyUnit**, select **EnemyCombatAI** and open **Local AMP Rules**. Keep **AMP Policy** enabled.

| Move | Where to edit | Macy's setup |
| --- | --- | --- |
| Basic attack | **Local AMP Rules → Regular Attack → Points** | 3. With **Spend Up To Available** off, Macy attacks normally at 0–2 and saves those points. |
| Ordinary skill | Add a **Skill** rule with its **Skill ID** or **Skill Class** and set **Points**. | For a class-based move, select the actual Blueprint class, such as `BP_MacyDoubleSlash`. Leaving both fields empty matches every ordinary skill. |
| Crossbow Frenzy | **EnemyOverdrive → AMP Cost** | 1. This cost takes precedence over ordinary skill rules. If Macy has no AMP, she holds the full gauge until she can pay. |

Put specific skills above any catch-all skill rule. The first eligible local match wins. The AI profile supplies defaults for moves without a local match. Easy difficulty suppresses ordinary enemy AMP. Frenzy still uses its dedicated cost.

## Player warning

When any living enemy enters Overdrive, the ready burst plays and the next HUD refresh shows **OVERDRIVE READY** with the same title used for targeting. This works at zero AMP. Several ready enemies share one line that wraps for long names. The warning stays visible alongside action announcements and tutorials.

During preparation the action banner names the enemy, skill and AMP cost. Other ready enemies stay on the warning line. If stagger cancels preparation while the gauge is full, the enemy returns to that line. Spending the gauge or falling in battle clears the enemy's warning.

**ATB → Overdrive Preparation** defaults to 1.2 seconds of battle time. A preparation override for the skill ID takes priority.

The cost is paid once at dispatch. Each hit uses the same damage bonus. On the ATB component of **BP_BattleController**, **Enemy AMP Damage Bonus Per Point** is set to 0.50. A 100-damage hit becomes 150 with 1 AMP or 250 with 3 AMP. Newly created native components default to 0.25.

## Another enemy

1. Add **Enemy Overdrive** to the enemy unit Blueprint and enable **Can Enter Overdrive** in the unit's defaults or the enemy row that initializes it.
2. Give the unit a positive **Max Overdrive Points** value. Set its AMP capacity at least as high as the cost.
3. Choose a hostile single-target skill from **DT_Skills** that reports completion through **OnSkillUsed**. Keep it out of the ordinary skill pool if it should only appear at full charge.
4. Compile and save the enemy. Check an encounter with a second enemy to make sure that the turn order continues after the skill finishes.

## Stagger

A stagger during preparation or while queued cancels that command. When an enemy is still filling its turn gauge, the next opportunity is skipped. An already dispatched attack finishes its animation and the next opportunity is skipped. A canceled command costs no unspent AMP or Overdrive. The enemy can choose the same skill again on a later turn.

The automation test **Reditus.Chapter.CaveWaves** covers Macy, Cerebus, charge, the entry burst, AMP and stagger recovery. Run the test with rendering enabled to verify the actual particle spawn. Headless runs check the configured particle asset. **Reditus.Presentation.EnemyOverdriveWarning** checks two enemy classes, zero AMP, simultaneous readiness, preparation, defeat and recharging.
