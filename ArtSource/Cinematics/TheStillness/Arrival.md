# Arrival at Silk Hollow Camp

Open `/Game/maps/SilkHollowCamp` and `/Game/Sequence/LS_ShelterArrival` together. The arrival has three PaperZD tracks, a camera and a fade. The `Camp | Airloft hand-in` actor owns both this sequence and the separate campfire conversation. Its **Arrival Sequence** and **Briefing** fields control the first visit.

## Editing the conversation

Use `/Game/DialogueSystem/CodeSpartanDialogues/DeepHeremus/LevelIntro/DeepHeremusCaveDialogue`. Edit the text on the existing nodes to keep their timing.

| Sequencer marker | Beat |
| --- | --- |
| Start | Caeser sinks to the ground, then Augustus follows. Airloft hovers by the cold fire pit. |
| D01–D03 | Augustus asks for a fire. Caeser is too tired to go out again. Augustus turns to Airloft. |
| D04–D06 | Airloft and Augustus discuss searching the ruins for seven scraps. |
| D07 and D08 | The keyboard and controller cloak hints share one camera beat. |
| Outro | Airloft heads to the cave exit. The quest begins when the sequence finishes. |

The dialogue widget controls reading time. If you add a node, add a marker named D followed by its two-digit node ID. Keep the Outro marker after the dialogue beats.

## Playing the story

Start in Deep Heremus with a save from before the opening. `ReachTheCave` transitions straight into the camp when its final shot ends. Saves already on the search continue from their current progress. After the seventh pickup, talk to Augustus and choose Yes to play `LS_SilkHollowCamp`. See [The Stillness](README.md) for the later scene and voice cues.
