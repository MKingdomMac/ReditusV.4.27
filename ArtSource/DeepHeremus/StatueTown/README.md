# Deep Heremus • Statue Square

The saved level is `/Game/maps/DeepHeremus`. In the Outliner, open **Deep Heremus / Statue Square** and focus **DH | Fabricius Square** to frame the paving around the existing statue. The buildings are scenic exteriors. The sand follows the original terrain.

- **DH | Lantern Tavern** occupies the northeast timber house site.
- **DH | Rose Cafe** has a terrace, café tables and parasols on Foundry Lane.
- **WY | 029 Lorry** uses the new salvage truck and retains the yard cover component. The garage uses a second instance.
- **WY | 245 Gate Pennant** and **WY | 246 Gate Pennant** use the rose standard. The original flag is still available elsewhere.

[RoseQuarter.json](Modules/RoseQuarter.json) records the rebuilt streets and props. The **from** field identifies an earlier actor reused in place. The statue, radial paving and two hand-placed market stalls are independent of the new assemblies. The small red clock house car uses [RoseCoupe.blend](RoseCoupe.blend).

`Placement.json` is a historical record of the 24 actors from the original installation. Each entry gives world position in centimetres, rotation in degrees (roll, pitch, yaw), XYZ scale and mesh suffix. Roadster and Wayfarer come from `/Game/Art/DeepHeremus/Highway`. The other meshes are in `/Game/Art/DeepHeremus/StatueTown`.

[Overview](../../../ConceptArt/DeepHeremus/RoseQuarter-Overview-Unreal.png) · [Shopfronts](../../../ConceptArt/DeepHeremus/RoseQuarter-Street-Unreal.png) · [Tavern](../../../ConceptArt/DeepHeremus/RoseQuarter-Tavern-Unreal.png) · [Café](../../../ConceptArt/DeepHeremus/RoseQuarter-Cafe-Unreal.png) · [Coupe](../../../ConceptArt/DeepHeremus/RoseQuarter-Coupe-Unreal.png)

[Ruin variants](Modules/README.md#ruined-storefronts) · [Apothecary](../../../ConceptArt/DeepHeremus/RoseQuarter-Apothecary-Unreal.png) · [Vintner](../../../ConceptArt/DeepHeremus/RoseQuarter-Vintner-Unreal.png)

## Modular buildings

See [the modular kit](Modules/README.md) for the reusable exteriors, snap heights and instructions for swapping a roof or adding a floor. The kit contains 59 reusable parts. Move the ground floor to reposition an assembled building. The original single-piece versions are retained as alternate assets. The original placement file records the positions and scales before fitting each modular assembly.

## Art sources

Open `Square.blend` to inspect the 15 models. Keep the three atlas PNGs beside it. Each FBX has one material slot and includes its authored collision hulls where applicable. `Meshes.json` lists triangles, hull counts and dimensions. The paving is visual only and follows the landscape sample in `Sand.json`.

The shared material `M_DH_StatueSquare` uses a 1024 × 512 pixel atlas, a tangent-space DirectX normal map and a linear mask with ambient occlusion in red, roughness in green and metallic in blue. Its controls are **Relief Strength** and **Exposed metal**.

## Regeneration

Run these commands from this folder with Node.js 22+ and Blender 5.2 on your path. Regeneration overwrites the exported meshes, atlases, Blender scene, metadata and stills. Preserve any manual changes first.

```sh
node Paint.cjs
blender -b --factory-startup --python-exit-code 2 -P Square.py -- --proof --stills
blender -b --factory-startup --python-exit-code 2 -P RoseCoupe.py -- --proof
blender -b --factory-startup --python-exit-code 2 -P Modules/BuildKit.py -- --preview --ruin-preview
```

For an existing UE 4.27 project, reimport only the edited FBXs or textures in the Content Browser. `ImportSquare.py` is for the first import in an empty destination and shares material setup with `../Highway/Haulage/ImportHaulage.py`. It does not place actors. Concepts and Unreal screenshots are in `ConceptArt/DeepHeremus` at the project root.
