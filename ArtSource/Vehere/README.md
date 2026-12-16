# From the ambush to the Felnis refuge

## Ambush

Open **/Game/maps/Ambush** and search the Outliner for **AM | Three approaches**. The objective is at (7200, −5400) on the open shelf. The original **LargeBattle** sequence is still in place.

To start on foot, approach the three stacks of supplies at the objective and press **E** or the **bottom gamepad button**. Use **1 / 2 / 3** or **D-pad left / up / right** to switch between the three squads. Move the active leader into an attacker to fight. The other lanes wait during battle. If an attacker reaches Caeser, the defense fails.

To start from the Level Blueprint, call **Request Start** on **AM | Three approaches** once the player's control has returned from the introduction. Use **On Defense Succeeded** or **On Defense Failed** for the next scene. The map leaves auto-start off so the encounter cannot interrupt an authored camera or start on fast travel. This map has no automatic progression into the shelter.

| Route | Squad leader | Opposing group | Speed in cm/s |
| --- | --- | --- | --- |
| West | Augustus | Slave Crown Unit | 92 |
| North | Airloft | Heremus Harrier | 71 |
| East | Hacked Harrier | Heremus Rover | 65 |

The third leader is a temporary guest. When the Felnis have a playable exploration pawn, replace **Fixed Squads [2] → Units [0]** with their party row. Caeser stays at the objective. His resting sprite is a stand-in until the wounded pose is available. The encounter borrows the exploration controller and restores the party afterwards.

The three spawns and nine waypoints are under **Ambush / Defend Caeser**. Squad starts are relative to the director. Leave their transform scale at one. This encounter uses **Stage Attackers** to keep the three groups out of sight before the defense starts and **Pause Routes During Battle** so other groups wait during turn-based fights.

## Felnis hideout

Open **/Game/Art/Vehere/FelnisRefuge**. The project starts this map by Caesar’s bed so the recovery scene can begin there. The camera is part of **Vehere | Shelter and stairs**. The exterior and the entire building share one level.

| Location | Where to go |
| --- | --- |
| Caesar’s bedroom | Walk up to the door on the left to return to the guest floor. |
| Guest floor | Approach the left curtained bed and press **E** or **Gamepad A** for Caesar’s room. Inspect the loose bookshelf beside it for the study. |
| Study | Walk through the opening on the left to return. |
| Roof | Approach the middle of the parapet. **E** or **Gamepad A** switches between sunset and the shooting star. |
| Shops | The green, ochre and red stalls mark supplies, weapons and armor. |
| Bar | The door at the left leads outside. Walk back up to the main entrance to return. |

Walk up the **right staircase** to climb from the bar to the shops, guest rooms and roof. To go down, walk into the **left stairwell** and come down toward the camera. Each flight has a sloped collision surface and side rails. The camera cuts to the adjacent room at the landing. There is no level loading on this route.

### Authoring scenes

* The scene marks in **Vehere / Scene marks** include Caesar’s bedside, the dispensary, the rooftop with Neo V, the night view, the safe and the exterior. The rooms are built on separate stages along X. Each stage is centered at the room number multiplied by 4096 cm. Keep the stage actor at the origin.
* Room indices are 0 bar, 1 shops, 2 guest rooms, 3 sunset roof, 4 study, 5 Caesar’s bedroom, 6 exterior and 7 night roof. The roof has two lighting states. From a sequence use **Set Lookout Night** to switch them.
* The project’s `CaeserSleeping_FB` runs behind a separate layer of blanket art. Turn off **Show Patient** when the sequence provides its own Caesar. The room camera yields when another camera takes control.
* [Room art and prompts](ColonyArt.md) · [Material code](Colony.hlsl). The material has adjustable **PixelRows** and **PaletteMix**. The native room art is projected in world space behind the player. Collision is separate. The earlier cutaway assets remain available for reference.
* This pass covers the building. The stalls, letter and safe are scenery. Merchant transactions, clue conversations, rewards and scripted story transitions are outside this pass.

[Bedroom](Bedroom.png) · [Guest rooms](GuestFloor.png) · [Shop floor](TradingHall.png) · [Tavern](Tavern.png) · [Study](Study.png) · [Rooftop](LookoutSunset.png) · [Night](LookoutNight.png) · [Exterior](InnEntrance.png)


## Runtime checks

I ran these checks in a separate copy of the project with an isolated save directory. The combat test moved the controlled squad near each attacker, then used movement to make contact. It boosted party stats and reduced enemy HP in memory to exercise the result screens. These values are absent from the maps and data tables. This test covers flow. Difficulty still needs a story-level playthrough with real equipment.

[Start the defense](DefenseStart.png) · [Three squads](DefenseInGame.png)

In the three-win test, the game switched to the battle camera for each lane. Augustus and Airloft returned to their last contact positions. After the third win, the original party leader returned to the supplies with the same active roster. A separate battle loss restored the original party. I also forced a breach at the objective to test the failure event.

The map check compared the transforms, labels, classes, bounds and asset references for all 318 original Ambush actors. LargeBattle retained the same sequence references. The scene designer can still call **Request Start** directly. The current setup expects three fixed squads. The guest records take starting equipment from DT_PartyMembers only when the character has no existing save record. After the encounter, those temporary records are removed.

The new hideout test drove the exploration character through 42 checkpoints across all eight stages, including both directions on three staircases, the bedroom, the hidden study and both skies. It used movement input and simulated interaction keys. The before files are in Saved/Temp/Finale/ColonyBefore. The installation manifest is in Saved/Temp/Finale/ColonyDeploy.

The baseline Unreal commandlet reported 39 distinct errors before and after the map changes. It exited with code 1. The development editor module compiled and the isolated game tests exited with code 0. A pre-existing EnemyNPC in Ambush still reports an unset PatrolPath. The commandlet and runtime checks do not establish a clean packaged build.

Local backups and checks are in `Saved/Temp/Finale/VehereDeploy` and `Saved/Temp/Finale/RidgeDeploy`. Keep the maps, their new Art assets and the Chapter1Reditus module changes together when transferring the work.

