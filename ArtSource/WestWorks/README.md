# Western Heremus and Rediit Camp

[Mill](Previews/Mill.png) · [Pipework](Previews/PipeDetail.png) · [Storage and lifting equipment](Previews/Refit.png) · [Shale and dry grass](Previews/Scree.png) · [Rendering study](RenderingStudy.md) · [Interactive guide](FieldGuide.html)

## Find the mine

Open **Heremus**, search for **WW Shaft 07** in the World Outliner and press **F**. The original Outliner label is still the search key. Look for the red split-tail standard on the brick arch in the game. The upper works and four chimneys are part of the portal mesh. The cart track and damaged belt flank the original entrance into **BanditCave**. Keep the middle lane open. The door, patrols, chests and level sequences are still the original actors.

* **Heremus West → Mine approach** contains the portal, rail sections, loaded trolleys and conveyor.
* **Heremus West → Pipework** contains the four double pipe runs.
* The two factories, three crawlers, crane, tanks and water tower use the existing actors at their original scales. Select the corresponding mesh under **Content → Art → Heremus → WestWorks → Refit** and use **Select Actors Using This Asset** to locate them. The crawler geometry remains in **Meshes**. These actors keep their original names.
* **Heremus West → Ground cover** contains 121 individual decorative actors in 46 groups. Search for **WW scree** to find them. The two grass meshes each use four triangles on two offset cards. **MI_WW_DryGrass** uses a hard two-sided mask and the existing **MPC_PlayerFoliage** contact signal. The radius is 77 cm and the bend distance is 11 cm. **SM_WW_Shale1** through **3** are small groups of faceted stones. Keep collision off for all five.
* The new props have collision disabled. The eight replacement placements use the original simple collision shapes. Preserve those shapes on reimport.

## Materials

The tanks, water tower, crane, pipe runs, ore carts and conveyor use **M_WW_Machinery**. **T_WW_Machinery** holds the painted panels, **_N** holds tangent-space normals, and **_RME** varies roughness and metallic values across paint, metal and rust. The two downpipes have independent bends. 

All three bulldozers use **SM_WW_Crawler** with geometry from the original **MeshyAI/BullDozer** asset in Unreal. **M_WW_CrawlerSteel** samples the original base colour and normal on the same snapped UV grid. It estimates exposed steel from brightness and saturation. The Blender crawler is an alternate concept. Keep the in-game crawler sourced from the original Unreal asset and leave the alternate out of reimports.

The buildings, track and portal share **M_WW_Masonry** in **Refit**. **T_WestWorks** is the pixel atlas. The red and green channels of **T_WestWorks_RME** hold roughness and metallic values. Emission is off. The banners, glass and lamp housings pick up the existing environment light.

The mill and tower use the same palette for their curved pipework. Edit the steel, copper and brass ramps in **foundry_art.py**. The bright and dark bands follow each bend. **millwork.py** builds the elbows and collars, plus the thin timber cutouts on boarded openings. The plank outlines and painted end grain share the same pixel coordinates. The water tower uses riveted steel stock for its frame.

Keep atlas cells 17 and 25 reserved for these details. The machinery atlas also contains a copy of those cells in its lower left corner. When changing the palette, reimport the color and RME textures for both materials together. For a quick visual check, see [the boarded doors](Previews/Boarding.png), [the pipe joints](Previews/PipeDetail.png) and [the tower](Previews/Tower.png). These renders use the Blender scene lighting.

On **Landscape1**, edit **WestWorks → Landscape → MI_Field_HeremusMine**. Ground tiles default to 200 cm and wall tiles to 254 cm. The material keeps the nine existing paint layer names. **Jagged Edges** varies which layer wins near mixed edges. Set it and **Luma Relief Bias** to 0 for an even threshold. **Auto Cliff** enables the slope override. **Shadow At Foot**, **Cliff Brightness** and **Normal Strength** control the appearance of steep rock. **Keep Original East Of X** defaults to −8500 for the shared landscape's eastern end. The other landscape actors keep their own materials.

For the tents, select a **RediitTent** in **RediitCamp**. In the first material slot choose **MI_CampCanvas_Ochre**, **MI_CampCanvas_Oxide** or **MI_CampCanvas_Sage** from **Content → Art → RediitCamp → Canvas**. The existing fade behavior comes from the original material parent.

## HD-2D preview

In the Heremus Outliner, look for **WW HD-2D | West preview**. Toggle **Enabled** for a comparison. The volume blends over 475 cm and has Infinite Extent turned off. Camera location controls the result, including during cinematics. The volume is placed in the open map for review. Saving Heremus keeps the volume with any other outstanding edits. To restore the volume after closing the level without saving, open Heremus and choose **File → Execute Python Script**. Pick **PreviewHeremus.py** in this folder. If the volume already exists the script leaves it alone.

Edit **MI_PP_HeremusWest** in **Content → Art → Heremus → WestWorks**. **Effect Strength** starts at 0.83. Zero bypasses the grade. **Reduce Orange Cast**, **Cool Shadows**, **Warm Highlights** and **Midtone Contrast** control the lighting balance. **Edge Sharpness** controls the four neighbouring samples. **Luma Quantization** blends in stepped brightness, **Luma Levels** sets the number of intervals and **Vignette** controls the corners. The pass runs after tonemapping. It affects the entire rendered scene inside the volume, including sprites. It leaves focus distance, motion blur and lighting actors alone. **HD2D.hlsl** contains the Custom node source. The master defaults to zero strength so the effect fades at the volume edges.

## Source art

**WestWorks.png** shows the current Blender kit. The images in **Previews/BeforeRuins** show the earlier geometry.

**HouseStandard.png** is the supplied cloth artwork. The mill, alternate crawler and portal share the same atlas region. The generator maps the image onto pleats and models the missing pieces in the hem.

**WestWorks.blend** contains the models and packed atlas textures. The grouping and sizes in the Blender preview are for viewing the kit together. The generator exports individual FBXs before placing them for the preview.

To regenerate the source files, use Blender 5.2 from the project root. This replaces the generated Blender scene and preview, so save any hand-edited versions separately first.

```powershell
blender --background --factory-startup --python-exit-code 1 --python ArtSource/WestWorks/build.py
```

The generator writes FBX and PNG import sources under `Saved/Temp/WestWorks`. It does not change Unreal assets or maps. Reimport only the intended assets. Use the existing material, imported normals and tangents, atlas UV channel 0 and lightmap UV channel 1. Keep automatic collision generation off.

**Unreal scripts.** The assets are already built. **ImportRefit.py** imports missing objects and refreshes the two factories. **BuildContactGrass.py** uses the project's existing foliage shader as the starting point. **BuildField.py** creates a new landscape master and instance when absent. **RefreshField.py** updates the existing field shader from **Field.hlsl** and points the grass meshes at the contact instance. **ApplyRefit.py** operates in the interactive Heremus editor, checks the actors in **WestActors.json** and reuses any existing ground cover. It leaves the level unsaved for review. The editor actor factory in UE 4.27 needs an interactive world for placement. The background test uses a separate path that skips spawning.
