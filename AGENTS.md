# Reditus art direction

Use pixel art first for all game environments. This is the owner's standing preference.

- Paint the visible detail in Aseprite at a consistent texel scale. Bricks and mortar, individual shingles, grain, cracks, wear, decoration, window tracery, and small hardware belong in the textures. Use restrained palettes, deliberate pixel clusters, and readable edges.
- Keep the 3D forms simple. Spend geometry on silhouette, perspective, real depth, walkable surfaces, collision, and moving parts. A brick wall should be a simple wall with a pixel brick texture. Avoid modeling individual bricks or tiles.
- Derive normal maps from the pixel artwork for relief on 3D surfaces. Use a separate emissive mask on illuminated glass. Keep the frames, joints, and walls readable in shadow. Use pixel sprites for lamps, foliage, and flowers.
- Check the result at the actual exploration camera distance in Unreal. Preserve the northeast shadow direction in Rediit Camp V2. Its courtyard reference is `ArtSource/CampOverlook/Preview/CourtConcept.png`.
