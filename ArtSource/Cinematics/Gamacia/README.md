# Last Light

A five-second anime timing test for the prologue after Gamacia's fight with Odin. The visual cue is Gamacia's refusal to give Odin the names. The cut uses the two in-game portrait designs as references. The sunset city, gestures, and sound design are proposals for this test. There is no recorded dialogue.

| File | Purpose |
|---|---|
| LastLight.mp4 | Full HD anime master for review, 24 fps with stereo sound |
| LastLight_Pixel.mp4 | Same cut and audio, with a 480 × 270 pixel pass enlarged 4× |
| Preview.gif | Silent loop for quick review at 12 fps |
| LastLight.wav | Separate 48 kHz stereo sound mix |
| LastLight.blend | Editable city layers and animated camera |
| last_light.py | 2D character linework, shading, timing, atmospheric effects and compositing |
| post.py | Sound synthesis and encoding settings |
| ruins.py | Blender scene generator for the original background |

## Timing

| Frame at 24 fps | Action |
|---|---|
| 0–31 | Push in on Odin. The scarf catches the wind as his visor flares. |
| 32–59 | Gamacia opens his eye, and his pupil narrows. |
| 60–119 | He lowers his shield, raises his head and bares his teeth. |

Character poses usually change every two frames. The eye opening and the fastest section of the lift change every frame. The final shot is a silent performance. If adding dialogue, retime the jaw keys in head() to the final recording.

## Re-render

The sources were run with Blender 5.2.5 and Python 3.12. Run these commands from a copy of this folder in a Python environment with Blender on PATH. A full render replaces the exports in the current folder.

```powershell
python -m pip install numpy==2.3.5 skia-python==144.1 imageio-ffmpeg==0.8.2
blender -b LastLight.blend -o "//cache/sky/v" -a
python last_light.py 0 46 80
python last_light.py
```

The numbered samples go into the cache folder. The final command renders all 120 frames. To rebuild the original architecture from scratch in a fresh directory, run `blender -b --factory-startup --python-exit-code 1 -P ruins.py`. That command regenerates LastLight.blend, replacing edits to that file.

The test lives outside Unreal's Content directory. It is separate from the playable prologue.
