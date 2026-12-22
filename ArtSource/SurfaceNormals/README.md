# Pixel art surface normals

[Coverage.csv](Coverage.csv) lists the mesh slots and materials checked in Unreal. It includes placed overrides, alternate materials and the separate Corydon sign face. The 59 static meshes in `/Game/Art` share textures wherever their UV layouts match.

## Adjusting depth

In the updated parent materials, look for **Surface detail → Relief Strength**. A value of 1 gives the authored strength, 0 flattens the detail and 2 exaggerates it. Use an instance for a local adjustment. The camp canvas instances and the original machinery use their existing master materials.

| Surface | How the normal is applied |
| --- | --- |
| Copper Bowser, Sundown Coach and Wayfarer | `M_DH_PassWrecks` selects the body or roof page with the same UV switch as the paint. |
| Lorry and Roadster | `M_DH_Salvage` samples a strip of 32-pixel tiles for the individual parts. |
| Heremus foundry, ore mill, mine portal and rail | `M_WestWorks` and `M_WW_Masonry` use their respective masonry atlases. Existing machinery maps handle the water tower and adjacent equipment. |
| Fabricius and Corydon billboards | Slot 0 stays flat. Slot 1 uses the Magicia Tower normal on the supports. Both signs share the existing frame mesh. |
| Water and sand | Spring flow uses the same panner as the water color. The storm samples the moving flow coordinates and leaves lightning and opacity independent. |
| Vehere and Felnis | The unlit background shaders use normal direction in their existing painted lighting. Their normal coordinates account for texture padding. |

## Regenerating the maps

1. In UE 4.27 run [ExportSources.py](ExportSources.py) with **File → Execute Python Script**. It exports 23 uncompressed texture sheets to `Saved/NormalInputs`.
2. From the project root use Node 22 or later to run `node ArtSource/SurfaceNormals/BakeNormals.cjs Saved/NormalInputs`. The bake adds two procedural maps for the salvage parts and sand grain. Supply a second directory argument to write into an existing scratch folder.
3. Reimport the corresponding normal textures in the Content Browser. Keep **Normalmap** compression and **sRGB** off. Preserve the existing address, padding and filter settings. Inspect the material at game camera distance under grazing light.

These are texture-derived tangent-space normals. The bake uses height masks, edge gradients and per-surface strength limits. It leaves the static mesh geometry, collision and original color sheets alone.

## In-level previews

[Heremus ore mill](OreMill.png) · [Deep Heremus Copper Bowser](CopperBowser.png) · [Corydon rose artwork](../DeepHeremus/CorydonBillboard/T_DH_CorydonBillboard.png) · [Earlier highway placement before the rose revision](../DeepHeremus/CorydonBillboard/Highway.png)

In Deep Heremus, open the NorthernOasis sublevel and find `DH | Corydon Billboard` under **Deep Heremus → Highway**. Its face uses `M_DH_CorydonBillboard`. It is outside the road, with collision and shadow casting disabled. The Fabricius poster still uses its own face material.
