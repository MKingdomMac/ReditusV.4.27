# Reditus  ·  The Heremus chapter

## Bandit Cave

The pre-fight sequence opens party setup. Closing it starts three Reavers. Winning plays the posse defeat sequence and starts Macy and Cerberus in the same arena. Neither encounter allows fleeing. The second victory starts Macy’s defeat scene. The active Deal with Bandits quest then progresses and turns in. Gregorios’s exit sequence takes the party back to camp.

| Combatant | Rule |
| --- | --- |
| Cerberus | Opens weak to Fire and Wind and resistant to Earth. The first stagger must completely end. Then Water becomes his weakness, physical and Earth damage are resisted, and Fire and Wind become neutral. |
| Cerberus | Checks for Lick on his third action since the last use. If Macy still has Protect, he waits for it to expire. Lick costs 15 MP, needs Macy alive, and cannot stack Protect. |
| Macy | Saves AMP for a three-point burst. The existing Easy difficulty exemption stays in place. Her enemy skill uses the enemy battle callback with the player’s Crossbow Frenzy name and effects. |

### Mining equipment

Open BanditCave and expand **Bandit Cave / Steamworks** in the World Outliner. Select an actor and press F to frame it. Search for **BC |** to show all 24 additions. Each piece casts shadows and has its own player blocker. Moving the piece moves its blocker. The camera and visibility traces pass through the blockers.

| Group | Where to look | Details |
| --- | --- | --- |
| Intake | Behind the first mine cart siding | Pressure vessels, copper pipes and scattered shale |
| Headframe | Rear wall at the loading bay | A weathered hoist and three conveyor sections ending in a spill |
| Tailings | Front edge of the cart yard | A low return belt and loose ore outside the playable lane |
| Pump station | The shelf over the deeper rail junction | An elevated water tank, pressure vessels and two pipe runs |

The machinery uses the existing meshes and materials under **Content / Art / Heremus / WestWorks / Refit**. No changes were made to the shared meshes. The machinery is static and does not require interaction. It adds no light or sound sources.

### Heremus mine approach

In **Heremus West / Mine approach**, select **WW Drill train** and press F. The engine sits on the outer haul line at (−21627, −7292, 894.7). The drills face the player approaching from outside. The two loaded trolleys are behind the cab. The route to the door runs between the train and the return conveyor.

The locomotive is a static prop. Its actor owns a player blocker. Its 1,414-triangle mesh uses M_DrillTrain and a single [256 × 256 atlas](T_DrillTrain.png) for the broken glass, window cobwebs, torn cab panels, split boiler jacket and rusted drill flights. The wheel treads sit 88.6 cm apart.

[Concept](Concepts/BanditDrillTrain.png) · [Blender render](DrillTrain.png) · [Editable model](BanditDrillTrain.blend) · [Mesh generator](DrillTrain.py)

## Return to Rediit Camp

After the second victory, speak to the High Priest with Deal with Bandits completed. The former walk-through trigger is disconnected. The interaction calls the existing ending sequence once, then the game autosaves, opens the scrolling credits, and returns to the main menu on the existing 55.55-second timer. Earlier quest stages and repeat conversations keep their previous dialogue.

## Northern oasis

Walk north past the airship dock in Deep Heremus. The old travel door is gone. Follow the carved rose pillars to the pool. The objective points to the rose at (11558, −28986, 1191). The basin loads with Deep Heremus and shares its navigation. The original DesertRose title map is unchanged.

The basin uses local copies of the two rose sequences. The successful branch should add one DesertRose key item, refresh inventory objectives, remove the actor and autosave. Check the unsuccessful branch for no award.

[North approach concept](Concepts/NorthApproach.png) · [Rose spillway preview](../DeepHeremus/RoseSpillway.mp4) · [Editing the oasis](../DeepHeremus/README.md)

## Quicksand

Finish Airloft’s waypoint puzzle and return with the party. The level sets `WaypointSet` after `AirloftFinishedDeploying`. Approach the second save point at (12677, −10229, 350). Neo V drifts between three pools while the other Felnis waits on the bank. Lead the target slightly. The hook takes about a third of a second to land.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Start the rescue | T | Y |
| Aim | A and D or arrows | Left stick or D-pad |
| Cast and reel | Space or Enter | A |
| Ease tension | Release | Release |
| Retry | Space or Enter | A |
| Leave | Esc | B |

The 24-second timer starts when the rescue opens. For custom scenes, use the placed **Airloft - Felnis rescue** actor. To have an intro launch the game, turn off **Show Rescue Prompt** and call **Start Neo V Rescue** from the intro’s Finished event once the player regains control within the rescue radius. Bind the closing scene to **On Neo V Rescued**. It fires once after the panel closes and play resumes. Cancelling before success leaves the game available. **Preview Draft Scenes** is off by default and only available in the editor.

See the [QuickSand cableway kit](../QuickSand/README.md) for the landing markers and towers.

Stay in the teal zone for about 3.5 seconds of accumulated pull. Slips and timeouts allow a retry. Success sets FelnisRescued on the active save object. Save normally to keep it across sessions. The separate Felnis flag for the bar name is unchanged. The far exit shows a closed-pass message while the Badlands map is absent.

[Quicksand concept](Concepts/QuickSand.png)

## Release checks

The concepts are art direction for a future environment pass. The current rescue uses a custom on-screen panel with temporary pixel art. Final 64 × 64 overworld frames and a continuous art pass across the maps remain open. Existing level sequence assets were preserved.

The headless Unreal tests are Reditus.Chapter.Quicksand and Reditus.Chapter.CaveWaves. The first covers dialogue, scene skips and hook timing at three frame rates. The second uses the game’s controller and combatant Blueprints in a test world, removes the guard roster, creates the boss roster, then checks phase and action behavior. A separate script checks the saved Blueprint links and the two assigned enemy lists.

Before release, play through both battles without skipping the party screen. Verify the in-game Protect icon and damage, the second victory, the conversation, the final camera shot, credits and return to title. Confirm the rose pickup and rescue survive saving and reloading. The project’s default game map is currently DesertRose. Confirm the intended startup flow before distribution. The Unreal commandlet also reports legacy Unknown structure load errors that need a clean cook check.

