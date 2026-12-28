# Reditus model art direction

Use simple 3D forms wrapped in detailed pixel art for new models and revisions across all maps. Judge the result at the gameplay camera distance.

- Model the outline, changes in depth, large openings, moving parts and forms that cast important shadows.
- Paint bolts, spokes, pipe bands, window frames, wood grain, worn edges and reflections into the texture. Use a few clear shades for each material. Keep a consistent pixel size across adjacent faces.
- Give each feature enough pixels to read beside the character sprites. Use nearest filtering. Check the texture at a distance and during camera movement for shimmer.
- Use flat or crossed sprites where a flat silhouette already works. See the [2D and 3D notes](../3d%20or%202d.txt).
- Keep player collision simple and independent of small visual details. When revising existing assets, preserve the pivot, world scale, routes, interaction clearance and sequence bindings.

## Reference model

The [Heremus drill train](Heremus/DrillTrain.png) uses one [256 × 256 pixel texture](Heremus/T_DrillTrain.png). Each cone has its spiral painted around the taper. The cab has arched windows painted on its sides. The wheels and crank rod have depth, while the spokes and hub bolts are painted. The smokestack has a real opening because the player looks down on it.

[Editable Blender model](Heremus/BanditDrillTrain.blend) · [Source](Heremus/DrillTrain.py) · [Chapter notes](Heremus/ChapterRoute.md)

## Local review images

The camp tour and some art notes link to local screenshots and animation previews. Git keeps the editable art and the camp concept references. To view the original review set on a fresh checkout, extract the following archive into the project root and skip existing files.

```sh
git archive --format=zip --output=../Reditus-previews.zip b74fb8a66 -- ArtSource/CampOverlook/Preview ArtSource/DeepHeremus/CrownRiders/Previews ArtSource/DeepHeremus/SilkHollow/BattlePreviews ArtSource/WestWorks/Previews
```

