# Camp exterior pixel art

Open [the comparison](Preview/Trades/Compare.html) to see the camp in Unreal. The gameplay views use Augustus and the existing exploration camera. The inspection shots use a separate test camera with depth of field disabled. No camera or map settings are saved by that test.

## Source

[Trades.aseprite](Trades.aseprite) is the layered color sheet. It keeps the old Town trim at upper left and the Court surrounds below it. The new front elevations, roof panels, shades and tower courses occupy the right half. The original Town and Court materials remain available to interiors and other props.

New large panels target 64 pixels per metre at unit scale. The front elevations match both house widths. The four tower storeys each have a separate set of front, flank, quoin and return panels. The 59-pixel rose is in the **GreatPortal** mesh. The banners keep their small emblem. The high priest's hall uses the original door proportions with added ironwork.

## Editing and export

- For color-only changes, edit the relevant layers in Aseprite and export the entire 2048 × 2048 canvas as T_RC2_Trades.png. Reimport just the color texture in Unreal. Preserve transparency and leave the panel positions intact.
- Trades.lua regenerates the source and all three maps from the original sheets and the painting instructions. Save manual edits separately before running it because it writes a fresh Trades.aseprite. For relief or light changes, update the painted height or emission values there. The normal map comes from the heights of adjacent pixels. The red channel in T_RC2_Trades_E selects glass and lit areas.
- To regenerate, run Aseprite in batch mode with this folder as the working directory.

```powershell
& 'C:\Program Files\Aseprite\Aseprite.exe' -b --script-param "dir=$PWD" --script .\Trades.lua
```

- For a changed layout, regenerate TradesUV.json with the same script, then run Town.py and Court.py in Blender 4.5 LTS. These scripts also export other meshes, so use a working copy when editing. Keep the original FBX material slot names for Unreal reimports.
- To rebuild just these exteriors from the exported files, use the Unreal Python console with the project loaded. This saves the three textures, three materials and eleven static meshes. The stairs retain their lantern slot and the tower keeps its existing camera cutaway.

```python
import runpy, unreal
from pathlib import Path
folder = Path(unreal.SystemLibrary.get_project_directory()) / 'ArtSource' / 'CampOverlook'
runpy.run_path(str(folder / 'Import.py'))['trade_build']()
```
