# Northwest Pass wrecks

In DeepHeremus, show the **NorthernOasis** sublevel and open **Deep Heremus → Highway** in the World Outliner. Both actors are independent of the road mesh.

* **DH | Airship Hauler** carries the blue Airship2 design. The fixed tail fan faces aft along local X. The nose points along local −X.
* **DH | Scrap Barricade** has its pivot at the centre of the passage, on the ground. Move and rotate this one actor to relocate the complete barricade. Local X spans the road. The clear collision gap is 266 cm at unit scale. Keep both ends clear of the parapet posts and check the slope after moving it.

Both use simple convex collision for the player and ignore the camera channel. Adjust **Relief Strength** and **Exposed metal** in the corresponding material under `/Game/Art/DeepHeremus/Highway`. The albedo uses nearest sampling. The DirectX normal map and the packed masks use linear data with sRGB disabled. Red stores ambient occlusion, green stores roughness and blue stores metalness.

## Art source

[Concept](../../../../ConceptArt/DeepHeremus/AirshipHauler.png) · [Hauler](HaulerPreview.png) · [Rear](RearPreview.png) · [Barricade](BarricadePreview.png)

Run `node Surface.cjs` with Node 22+ to bake both material sets from their original 1536 × 1024 PNGs. The region masks in that script and the UVs in Haulage.py use the same pixel coordinates. If the art moves on the sheet, update both.

Run `blender -b --factory-startup -P Haulage.py -- --proof` in this folder with Blender 5.2 to rebuild the FBXs with their UCX shapes and preview renders. The generator runs only in background mode. ImportHaulage.py runs in Unreal 4.27 for initial import. It skips existing assets to retain editor changes. For an existing project, use Reimport on the changed source files.


