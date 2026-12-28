# Using the Reditus quest plugin

You can author quests in the Unreal 4.27 Editor using Data Tables, the Reditus Quest Graph editor, the Dialogue editor, and Sequencer.

## Where things go

| Asset | What you edit there |
| --- | --- |
| `DT_Quests` | Simple quest definitions, objectives, turn-in items, and rewards. |
| **Reditus Quest Graph** | Story quests with stages, branches, prerequisites, and cutscenes. |
| `DT_QuestCatalog` | The registered rows for graph quests. **Compile & Register** writes these rows. Use them when choosing a graph quest in another asset. |
| `DT_QuestNPCs` | The NPC's appearance, assigned quest, and dialogue. |
| `DT_QuestObjectives` | Map destinations linked to specific quest objectives. |
| Dialogue asset | Custom lines, replies, quest-state conditions, and actions. |

Find the quest tables and **`BP_QuestNPC_New`** under **Content → Reditus → Story**. The existing story graphs are under **Content → Reditus → Graphs → Story**. A **row handle** has two parts. Select the **Data Table** first, then pick the **Row Name** from its list.

## Make a simple fetch quest

This example asks the player to bring back two Black Roots.

1. In **`DT_Quests`**, add a row such as `CampBlackRoot`. Enter the title and description. Set **Is Main Quest** if it belongs in the main quest category. The **Markers** settings control overhead and minimap visibility.
2. Add one entry under **Stages**. Give it a **Stage ID**, such as `Gather`. Add an objective with **Objective ID** `GatherBlackRoot`, **Kind** set to **Collect Item**, **Item Row** set to `DT_MiscItems` → `BlackRoot`, and **Required Count** set to `2`.
3. To take the Black Roots at hand-in, add the same item row to **Turn In Items** with **Amount** `2`. An empty **Turn In Items** list lets the player keep what they collected. Set the reward under **Rewards**. For a recipe reward, select a row from `DT_Recipes` and use **Amount** `1`.
4. In **`DT_QuestNPCs`**, add a row for the giver. Set **Display Name** and the NPC's flipbooks. Set **Quest** to `DT_Quests` → `CampBlackRoot` and **Dialogue Mode** to **Simple Quest Text**. Fill in the **Offer**, **Reminder**, **Ready to Deliver**, and **Completed** text. The plugin supplies the dialogue flow and handles the exchange.
5. Place **`BP_QuestNPC_New`**. On its **Reditus Quest NPC** component, set **Definition Row** to your NPC row in `DT_QuestNPCs`. Give this placed NPC a unique **Persistent NPC ID**, such as `RediitCamp.BlackRootGiver`. Save the two tables and the map.
6. In Play in Editor, accept the quest, collect the two items, and return to the same NPC. Check the journal, inventory exchange, and reward. An inventory that already contains the items can open the hand-in branch immediately.

**Simple Quest Text** supports one stage with collection or defeat objectives and at least one required objective. Use **Dialogue Assets** for authored branches, multiple stages, or the **Own Any Recipe** objective.

## Make a story quest with custom dialogue

1. In the Content Browser, choose **Add New → Reditus → Reditus Quest Graph**. Give it a unique asset name. The graph starts with **Start Quest**, one stage, and **Ready for Turn-in**.
2. Open **Quest Settings** to set the title, prerequisites under **Required Completed Quests**, rewards, and overall cutscenes. Select a stage in the graph to edit its objectives. Use **Add Stage** and connect its pins to extend the flow. Click **Compile & Register**, then **Save**. The new row appears in `DT_QuestCatalog`.
3. In `DT_QuestNPCs`, set your NPC's **Quest** to the registered row and **Dialogue Mode** to **Dialogue Assets**. For one tree, assign it to **Fallback Dialogue** and use conditions on its branches. Use **Extra Rules** if the same NPC needs to react to a second quest. The plugin checks those rules in order, then the NPC's individual dialogue slots and any dialogue set on the quest graph, then the fallback.
4. In the Dialogue editor, add a **Reditus Quest State** condition to a branch and choose **Required State**, such as **Available**, **Active**, **Ready to Deliver**, or **Completed**. Use **Quest Row Override** when the condition refers to a different quest. On the appropriate answer or line, add a **Reditus Quest Action** event, such as **Start Quest** to accept or **Turn In Quest** to complete a ready quest.

For a talk or scripted objective, use **Report Objective Event**. Match **Objective Kind** and **Target ID** to the quest objective. Give each one-time event a distinct **Unique Event ID**. **Turn In When Ready** lets the same event hand in a quest once its requirements are met.

For a map destination, add a **Reach Location** objective and a matching row in **`DT_QuestObjectives`** with the quest, stage ID, and objective ID. Place **`BP_QuestObjective_New`** and select that row on its quest objective component. To count arrival, call **Report Objective Reached** on the component from the destination trigger Blueprint with a unique event ID.

## Have an NPC leave on the next visit

Set **Departure Quest** in `DT_QuestNPCs` to the quest started by the relevant dialogue choice. On the placed actor's **Reditus Quest NPC** component, give it a unique **Persistent NPC ID** and choose **Until Reload Dialogue** under **Persistence**. The NPC stays for the rest of this visit, loses the quest marker, and uses that dialogue if approached again. Loading the map again removes the NPC for that save. Leave **Until Reload Dialogue** empty for the usual immediate departure.

For example, the girl by the well in Rediit Camp uses `GirlByTheWellNegativeResponse` after a lie. Telling the truth takes a separate branch and grants the Child's Relic once.

## Connect a cutscene

- For a scene that starts after a quest completes, add it under **Quest Settings → On Complete Sequences**. For a scene that starts from a specific conversation branch, add **Reditus Quest Action → Play Quest Scene** to that node and fill in **Scene**.
- Pick the **Sequence** asset. For a sequence already placed in a level, add a unique **Actor Tag** to that Level Sequence actor and enter the same value in **Placed Actor Tag**. Set the placed actor's playback input settings for the scene. After copying a scene to a new map, check its actor and camera bindings in Sequencer.
- To show dialogue during the scene, fill in **Dialogue** in the quest scene settings. At the matching Sequencer event key, wire the Director Blueprint event to **Play Quest Scene Dialogue** and the director's **Player** variable to the node's **Player** pin. The plugin pauses for the dialogue and resumes the sequence when it closes.
- Set **Start Quest On Completion** to start the next quest after the scene finishes. Set **Turn In Quest On Completion** to finish an already-ready quest after the scene. Each field is on the scene entry.
- To open a different conversation at a later story beat, add a Quest NPC component with its own definition row. Turn off **Bind To Owner Interaction** on that component. Call **Open Quest NPC Dialogue** with the actor from the level event that owns the story beat.
- For a story deadline with no countdown, enable **Allow Story Failure** on the untimed stage. Route the **Ready to Deliver** dialogue to **Turn In Quest** and the **Active** dialogue to **Fail Quest**. Place the failure event at the story deadline so players can still collect the item on earlier visits.

## Worked example in RediitCamp

1. **`DT_QuestNPCs` → `Herdsman`** links the placed Herdsman to the single conversation tree **`Herdsman1`**. Its branches cover the introduction, recipe reminder, recipe hand-in, and completed dialogue.
2. The introduction completes **Herdsman Blacksmith** and awards **two Hard Armor Suits**. The quest's **On Complete Sequences** entry plays `CraftTutorial`. That entry shows `D_CraftTutorial` and starts **Find A Recipe** at the end.
3. **Find A Recipe** has **Own Any Recipe** with **Required Count** `1`. Leave **Item Row** empty for this objective. A valid recipe in the inventory makes the quest **Ready to Deliver**. The recipe stays in the player's inventory through the hand-in.
4. The **Ready to Deliver** branch in `Herdsman1` plays `CraftTutorial2` with `D_CraftTutorial2`. Its **Turn In Quest On Completion** field completes **Find A Recipe**. The forge checks that completed quest before opening the crafting and upgrade menu.

### Pimp Out My Droid

The placed `PimpOutMyDroid` actor uses `DT_QuestNPCs` → `TechEnthusiast` and the `TechEnthusiast` dialogue tree. The tree uses quest conditions for the offer, reminder, hand-in, and invitation. The quest requires and consumes three `DroidSparePart` items and awards 15 gold. After the exchange, the **Reditus Dialogue Particle Effect** targets the tagged mech in camp. **Come fight with us** uses **Reditus NPC Action → Recruit** and the `TechEnthusiastMech` row in `DT_PartyMembers`. It joins the active party when there is room and goes to the reserves when the party is full. Its starting combat setup comes from Hacked Harrier. Edit `TechEnthusiastMech` to tune the droid independently.

### Heremus Rose

In the existing `TheresaDesertRose` cutscene, the common line in `MomentofDecision` starts the quest before the two original replies. The `DesertRose` map adds the `DT_KeyItems` → `DesertRose` row. Holding the rose makes the quest **Ready to Deliver**. The player can keep searching after ordinary visits to camp.

Use the RediitCamp Level Blueprint event **Play Heremus Rose Return** at the later wedding conversation. It opens `HeremusRoseReturn` on Theresa's quest component. **Ready to Deliver** gives the rose to Theresa and awards her ribbon. The **Active** branch records the missed quest after the dialogue. A later scene can check **Completed** or **Failed** to play the appropriate story beat.

## Duplicate a quest chain

1. Duplicate the quest graphs with unique asset names and use **Compile & Register** on each copy. Then update the copies' prerequisites and scene completion fields to use the new catalogue rows. Compile and save the changes.
2. Duplicate the dialogue tree if you want independent text and branches. Update the copied conditions, quest actions, and scene fields to use the new rows. Give copied scripted objectives and events their own **Target IDs** and **Unique Event IDs**.
3. Duplicate the NPC definition row, update its **Quest**, **Fallback Dialogue**, and any **Extra Rules**, then assign the new row and a new **Persistent NPC ID** on the placed NPC. For a separate forge unlock, set **Get Story Quest Status** in the copied Forge Blueprint to the new quest row.

Keep the original Quest IDs and Persistent NPC IDs stable when editing a quest that players have already saved.

## Check a quest that gets stuck

| Symptom | Check in Unreal |
| --- | --- |
| Quest never starts | Compile and save a graph quest with its catalogue. Check both parts of the row handle and confirm the accepting branch has a **Start Quest** event. In a Level Blueprint, **Make Data Table Row Handle** lets you set the table and row explicitly. |
| NPC shows the wrong line | Check its **Definition Row** and the order of **Extra Rules**. In the dialogue tree, inspect **Required State** and **Quest Row Override** on that branch. |
| Quest is ready and the exchange stalls | Check that the player still has each **Turn In Items** amount. For custom dialogue, check the **Turn In Quest** action or the scene's **Turn In Quest On Completion** field. |
| A cutscene never starts or finishes its handoff | Check the unique placed actor tag, the selected sequence, the Director Blueprint's dialogue event, and the quest row selected on scene completion. |

For a story quest, test the offer, progress, hand-in, and return visit on a fresh test save. Reload the test save after completion to check that the completed state persists.
