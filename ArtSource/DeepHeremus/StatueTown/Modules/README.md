# Statue Square modular exteriors

The artist can work directly in the Unreal Outliner. Open **Deep Heremus / Statue Square** and expand a building. The parent actor is its ground floor. Move or rotate that actor to move the attached pieces. Swap a child mesh in **Details → Static Mesh** to change its appearance. The original one-piece meshes remain available in the parent Content folder.

## Shops and homes

The eleven base meshes share a 600 × 450 cm footprint. Each floor spans 300 cm. The pivot sits on the centre line of the building at the bottom of the story. Foundations continue below the pivot into the sand. The entrance faces local +Y in Unreal. Use **relative** coordinates when a part is attached. For the character-sized streets, use the **s** values in [RoseQuarter.json](RoseQuarter.json) as the parent actor’s world scale. Typical Z scales run from 0.44 to 0.46. Use yaw 0°, 90° or 180° with zero pitch and roll. Keep all child rotations relative to the root. The walking sprites for Augustus and Macy are 72 and 75 units tall. The Rose Hall entrance measures about 107 units including the arch.

| Piece | Local position in cm | Notes |
| --- | --- | --- |
| `Base_*` | 0, 0, 0 | Ground floor with collision. The inn has a narrower footprint below the overhang. |
| `Floor_*` | 0, 0, 300 or 600 | Add another 300 for each additional floor. |
| `Roof_*` | 0, 0, 300 × floor count | Swap a broken gable, dormer, single or twin slate cap, collapsed roof, corrugated roof or terrace in place. |
| `Trim_Balcony` | Same as upper floor | The optional `Trim_Rose` hangs from the balcony at the same coordinates. |
| `Trim_Bistro`, `Trim_RoseCrest` | Same as `Roof_Terrace` | Move or remove these with the terrace. |
| `Trim_Wheel` | Same as `Roof_Corrugated` | Small sign on the garage gable. |
| `Trim_Loggia`, `Trim_Swags` | Same as upper floor | Projecting stone balcony on `Floor_Orchard`, or bunting on `Floor_Rosery`. |
| `Steps_RoseWalk` | 0, 0, 0 | Standalone alley stair with a closed upper entrance. |
| Other `Trim_*` and `Dress_*` | 0, 0, 0 | Shop signs, awnings and separate street props. Match the awning to the door position. |

For example, to add a floor to the café, move the terrace, rooftop rose and bistro set to relative Z 600. Attach a `Floor_Gallery` to the café base at relative location (0, 0, 300), zero rotation and unit scale. Keep the striped awning at street level.

The clock house, rose arcade, water tower and market use their own sets of three fitted pieces. The assembly offsets for all 31 examples are in [Modules.json](Modules.json). The **scale** values shape the Blender examples at authoring size. The recipe **pieces** list contains each mesh suffix and its local Z offset in cm.

## Ruined storefronts

The [ruin preview](Ruins.png) shows the tavern, Rose Hall and vintner above the jeweller, apothecary and café. The bottom of each foundation sits below the sand in Unreal. The broken casements and breached walls open onto shallow furnished rooms. The original collision volumes keep the interiors inaccessible.

Ten buildings in [RoseQuarter.json](RoseQuarter.json) use the new variants. Their original assemblies are still available. Keep the existing parent transforms when changing parts. Each matching pair has the same piece order, local heights and collision shapes.

| Building in the level | Current assembly | Original assembly |
| --- | --- | --- |
| Lantern Tavern | Lantern Tavern Ruin | Lantern Tavern |
| Rose Hall | Rose Hall Ruin | Rose Hall |
| Vintner | Vintner Ruin | Vintner |
| Rose Cafe | Rose Cafe Ruin | Rose Cafe |
| Apothecary | Apothecary Ruin | Apothecary |
| West Jeweller | Goldsmith Ruin | Goldsmith |
| Weavers | Lodgings Ruin | West Lodgings |
| Canal House | Canal House Ruin | Canal House |
| Overlook | Glasshouse Ruin | Glasshouse |
| Sunken House | Lodgings Collapse | East Lodgings |

Use `Roof_Rafters` directly over `Floor_Fallen` or `Base_Dispensary` so the remaining roof rests on the surviving left wall. Snap `Trim_Standard` to the same Z as `Floor_Fallen`. The torn awning `Trim_Remnant` sits at the base of `Base_Dispensary`. Keep the tavern sign on the base when fitting `Floor_GuttedInn`. The parts in [RuinKit.py](RuinKit.py) use the same pixel art, normals and packed material maps as the rest of the kit.

## Artwork

[StatueSquareKit.blend](StatueSquareKit.blend) contains all 59 reusable parts marked as Blender assets and 31 assemblies made with linked mesh data. The source pieces are in the **Parts by snap plane** collection. Each example has its own parent Empty. Unhide the UCX meshes to inspect collision. Keep the base colour, normal and ORM textures one directory above the Blender file.

[First street](Street1.png) · [Second street](Street2.png)

To regenerate from this folder with Blender 5.2, run the following command. It overwrites the kit FBXs, scene, manifest and three preview renders. Save independent artwork separately.

```sh
blender -b --factory-startup --python-exit-code 2 -P BuildKit.py -- --preview --ruin-preview
```

The generator reuses the mesh construction and atlas in [Square.py](../Square.py). [ImportKit.py](ImportKit.py) imports missing assets and verifies the shared material, dimensions and collision hull count. For revisions to an existing FBX, use Unreal's **Reimport** command.

## Optional assembly helper

[Assemble.py](Assemble.py) supports creating another building at native size in the current editor level. In Unreal Python, adjust the location in centimetres before running the example. The script leaves saving to you.

```python
import os, runpy, unreal
script = os.path.join(unreal.Paths.project_dir(), "ArtSource/DeepHeremus/StatueTown/Modules/Assemble.py")
kit = runpy.run_path(script)
with unreal.ScopedEditorTransaction("Place a tavern"):
    new_inn = kit["spawn"]("Lantern Tavern", location=(0, 0, 0), yaw=0, name="Second inn")
    new_inn.set_actor_scale3d(unreal.Vector(0.488, 0.439, 0.447))
    kit["check"](new_inn, "Lantern Tavern")
```
