// Both illustrated sheets use the same 1536 x 1024 grid. UV0.x selects the page.
float3 paint = lerp(SideArt.rgb, RoofArt.rgb, step(1.0, SheetUV.x));
// Inside broken windows the chroma key becomes the unlit cab interior.
float key = step(paint.r*1.16+0.035,paint.g);
return lerp(paint, float3(0.012,0.007,0.013), key);
