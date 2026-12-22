# Fallen skyscraper

In DeepHeremus, find `DH | Fallen Skyscraper` under `Deep Heremus/Highway` in the World Outliner. The building and debris move together. The original placement is XYZ (−10555, −15750, 1060) cm with 3° yaw and unit scale. The stepped crown points north. Debris follows the downhill slope toward the foreground boulders.

The single material on `SM_DH_FallenTower` shares the Magicia Tower color atlas and tangent-space normal map. The local ORM texture uses red for occlusion, green for roughness and blue for metallic. The parent material exposes **Relief Strength** and **Exposed metal**. The placed actor blocks pawns and ignores cameras. Six convex hulls cover the main masses, leaving small fragments free of individual collision.

## Source

- `FallenTower.blend` contains the editable model and a preview dune. The FBX contains the tower and six UCX hulls only.
- `Dune.json` holds local surface elevations in meters sampled from the landscape. Check the rubble against the sand if you move or rotate the actor.
- Run `node Masks.cjs` with a Node version that supports `zlib.crc32` to regenerate the ORM texture. Run `blender -b --factory-startup -P FallenTower.py -- --proof` in this directory to regenerate the FBX, Blender source and preview with Blender 5.2. This overwrites those files. Keep any hand-edited Blender source separate.
- `ImportTower.py` handles initial asset creation in Unreal 4.27. For an existing mesh, use **Reimport** in the Content Browser after updating the source FBX. The actor placement is part of the persistent map.
