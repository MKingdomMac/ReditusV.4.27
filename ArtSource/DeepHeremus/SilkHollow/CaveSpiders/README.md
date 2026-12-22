# Silk Hollow spiders

All three roaming spider types use **SH | Battle Grotto**. Choose their rows in **Table Enemy Spawns** on the EnemyNPC. The grotto has four enemy markers. The table spawn branch in BP_BattleBase skips markers beyond the end of the lineup.

| Row in DT_Enemies | Role | Starting HP | Speed | Action time | Attack selection |
| --- | --- | ---: | ---: | ---: | --- |
| Silkweaver | Spotted web caster | 160 | 19 | 2.20 | 60% bite, 40% Webbing |
| EmberSkitter | Copper jumper | 113 | 23 | 1.95 | Leaping bite |
| Broodling | Half-size Spider Boss | 160 | 19 | 2.20 | 65% single bite, 35% Poison Ball |

Weights live in `DT_Enemies → Skills`. A blank handle means a normal attack. Bites use normal accuracy and blocking. All three spiders retain poison immunity.

## Ember Skitter

The Skitter leaps from its idle position and bites in midair on drawing eight, 140 ms into the 400 ms attack. It rebounds and lands on the original spot. The 20 ms crouch and the lift are drawn in Aseprite. The contact shadow stays on the floor.

`ABP_EmberSkitter` assigns the attack to Leap Sequence. The parent `UReditusLeapingMelee` moves the sprite toward the usual melee destination and back using the PaperZD playback clock. The Bite notify still triggers the normal damage event. Units without a leap sequence use ordinary movement.

## Broodling

Broodling uses the Spider Boss Aseprite strips at 2 pixels per Unreal unit. Its own PaperZD attack stops after the first 14 drawings, with one Bite at 350 ms. The stinger and slam are exclusive to the boss. The cast releases a projectile at 650 ms.

The skill, projectile and buff have separate `BroodlingPoisonBall` rows in `DT_Skills`, `DT_Projectiles` and `DT_Buffs`. The Earth projectile moves at 750 units per second. A successful block prevents poison. An unblocked hit rolls a 50% base chance before resistance. The boss keeps its own PoisonBall rows.

## Battle reactions

Each spider has a looping Idle and a separate IsHit reaction. The Staggered flag selects a one-frame flipbook made from the first idle sprite. Hits can interrupt this pose. Once the hit ends the spider holds still for the rest of the stagger, then resumes its idle. The Spider Boss uses the same rule.

| PaperZD Blueprint | Idle frames | Hit frames | Staggered frames |
| --- | ---: | ---: | ---: |
| ABP_SpiderBoss | 16 | 10 | 1 |
| ABP_Broodling | 8 | 10 | 1 |
| ABP_Silkweaver | 8 | 5 | 1 |
| ABP_EmberSkitter | 8 | 5 | 1 |

To retime the jump, keep the Bite notify in AZ_EmberSkitterAttack aligned with the start of drawing eight of F_EmberSkitterAttack. The current flipbook runs at 50 fps with frame runs of 1, 1, 1, 1, 1, 1, 1, 2, 1, 2, 2, 2, 2, 2. The Silkweaver bites at 350 ms.

## Webbing

`DT_Skills.Webbing` targets one living opponent and uses `DT_Buffs.Slow`. A net arcs overhead, unfurls and drops on the target. It costs 0 MP and deals no damage. The PaperZD release notify on frame 9 supplies `F_Webbing` to Release Webbing. The 0.84-second flight uses the animation clock, followed by 0.56 seconds for the net to break up. The attack is a status effect, so neither evasion nor blocking stops it.

Slow halves ATB gain for three personal cycles. Reapplying it refreshes the effect. Webbing guarantees Slow even against resistance. Other sources of Slow use the normal checks. Tune the shared effect in the Slow row.

## Art

Silkweaver, Ember Skitter and Webbing use 128 × 128 battle frames. The four directional patrol files per spider stay at 64 × 64. Broodling shares the boss's 256 × 256 art and uses the Aranea patrol sprite. The two battle masters here have Idle, Walk, Attack, Hit and Dies tags. The Silkweaver also has Cast. `Webbing.aseprite` holds the separate net. Run the exports from this directory in Aseprite after saving edits.

```
aseprite -b --script Export.lua
aseprite -b --script WorldExport.lua
```

`Draw.lua` and `Patrol.lua` generate the masters from scratch and overwrite them if run in this folder. Draw.lua reads the side profile and patterned shell from frames 6 and 14 of SpiderRandomSprites.aseprite. Set the Aseprite script parameter `source` to that file if you move it. The Contact layer stays on the ground through the leap. The preview images and GIFs are for review. EmberSkitter.gif shows the timing of the jump, recoil and stagger pose. Only the frame strips are imported.

Reimport the strips into the matching enemy folders under `/Game/Flipbooks/EnemyNpcFlipbooks/SideViewBattler/DeepHeremus` or `/Game/Flipbooks/EnemyNpcFlipbooks/OverWorld/DeepHeremus`. Each frame has a centered pivot. Battle pixels per Unreal unit are 1.10 for Silkweaver, 1.20 for Ember Skitter and 2.0 for Webbing. These preserve the existing scale and release location. Both PaperZD battle Blueprints are under `BattleAnimSources/EnemyUnits/DeepHeremus`. Frame 8 triggers the bite via the shared Heremus Melee event. The roaming actors keep Pixel 2D on the map.

## Encounters

| Patrol | Battle |
| --- | --- |
| West, Spillway | Broodling |
| East | Ember Skitter |
| Overlook, Veil | Silkweaver |
| Basin | Silkweaver and Ember Skitter |
| Hatchery | Ember Skitter and Broodling |
| Funnel | Silkweaver and Broodling |
| Gallery | Two Ember Skitters |
| Shelf | Broodling and Silkweaver |
| Burrow | Broodling and Ember Skitter |
| Guard | Ember Skitter, Silkweaver and Broodling |

The roaming sprite matches the first enemy in each group. The Spider Boss stays separate from these patrols.

[Basin battle](../BattlePreviews/BattleGrotto.png) · [Guard battle](../BattlePreviews/BattleGrottoGuard.png)
