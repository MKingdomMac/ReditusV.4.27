# The Stillness

Open SilkHollowCamp and LS_SilkHollowCamp together. The four PaperZD tracks control Augustus, Caeser, Airloft and the seated pair. The two cameras and all the scenery are in the camp level. The Mount of Meditation is a separate set off to the side of the playable cave. No map transfer is needed.

## Dialogue and voices

All 27 lines belong to /Game/DialogueSystem/CodeSpartanDialogues/DeepHeremus/LevelIntro/CampfireConversation. The fuel question remains in YouGotIt.

Use Dialogue/Stillness_Voice_Cues.csv for speaker names, recording filenames, direction, start timecodes and available seconds. The three text files have only the spoken lines, in recording order. Import the recordings as sounds and assign each one to its corresponding node's Sound field in CampfireConversation. The scene uses the existing dialogue widget. No speech recordings are included.

## Preview and timing

| Marker | Sequence time at 30 fps | Action |
| --- | --- | --- |
| D01 | 00:01:12 | Augustus asks for a light |
| D02 | 00:04:12 | Airloft rises over the pit |
| D03 | 00:10:18 | The fire is lit and the two men warm their hands |
| D14 | 01:10:00 | Cut to the Mount of Meditation |
| D16 | 01:19:03 | Theresa leans against Caeser |
| D21 | 01:51:15 | Return to the cave on “Even you.” |
| D25 | 02:11:00 | Caeser turns toward the entrance |
| Outro | 02:25:06 | Retreat and fade |

The sequence runs 151 seconds when scrubbed continuously. During gameplay the dialogue controls pacing. The camera waits near the end of each line until the player advances. Advancing early can skip the remaining motion. Keep the D markers paired with their dialogue node IDs. If retiming the two cuts, keep the adjacent hold markers, fades and camera cuts aligned. The cave and vision have different costume poses, with the same dialogue portraits.

The Camp | Airloft hand-in actor controls Camp Theme, Camp Wind and Ignition Time. Sound playback and the quest firelight are handled in gameplay. To check them, turn in seven pieces of scrap wood and accept the hand-in. The full party returns at the end of the sequence.

## Source art

Cast.aseprite contains the cave performances. Pair.aseprite contains the seated vision poses. Embers and Leaf provide the spark and drifting leaves. Sheets contains the cast and effects textures. FlipbookFrames.txt lists clip name, sheet, frame width, frame height, playback rate and zero-based frame numbers with hold counts. AirloftHover uses the game's existing drone frames.

## Mount of Meditation

Open SilkHollowCamp, then LS_SilkHollowCamp. The mountain shot runs from D14 at 01:10 to D21 at 01:51:15. Check D16 for the seated pair and the end of D20 for the widest view. The camera moves on the Mount of Meditation transform track. Keep the pair on its existing PaperZD track.

Find the scenery in the World Outliner under Airloft Camp / Stillness / Overlook. All set pieces share the same pivot. Summit and Valley form the 3D terrain. RailWest and RailEast are individual 3D wooden fence sections. Lichen contains the rocks. The near oak, pines, shrubs, flowers and grass use flat pixel-art cutouts at different depths, grouped into five meshes. The furthest peaks and sky share a painted backdrop. The scenery has no collision.

Afternoon is the warm key light and Reflected sky is the fill. Both are local to the mountain set. The GodRays actor supplies feathered shafts and glints through the branches. Adjust M_Sun to change their intensity. The material uses additive blending and requires no global fog change in the cave.

The current source art is in Overlook/HeremusFlora.aseprite and Overlook/HighCountry.aseprite. Export each to its matching T_ PNG in that directory and reimport from /Game/Stillness/Overlook. Preserve the atlas dimensions and the bottom of each tree. MountOfMeditation.aseprite and the previous scenery sheets are archived first-pass artwork and are no longer placed in the shot.

The materials are editable in Unreal. The HLSL files in Overlook hold copies of the custom expressions. The files are source references and the game reads the saved Unreal materials. Mount.py describes the mesh geometry in centimetres. It generates intermediate triangle data for the authoring tools. To run its numeric ground checks, run Mount.py followed by Verify.py in a scratch copy. Neither script is needed for playback.

