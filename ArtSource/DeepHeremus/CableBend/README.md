# Deep Heremus | Cable Bend

Open `/Game/maps/DeepHeremus`. Expand **Deep Heremus → Cable Bend** in the World Outliner. Search for `CB |` to select the scenery. The two gameplay actors are in **Travel**.

From the save point south of the salvage yard, follow the cart tracks west past the lorry. At the toppled wheel, turn north between the cliffs and walk into the moving dust. The salvage yard gate stays available as a separate branch.

| Landmark | X | Y | Z |
| --- | ---: | ---: | ---: |
| Start of trail | -15730 | -12570 | 1120 |
| Broken wheel | -21645 | -11245 | 1005 |
| Return from QuickSand | -23165 | -12150 | 1242 |
| Travel to QuickSand | -23200 | -13050 | 1175 |

Coordinates are in Unreal centimetres. The existing overlap Blueprint uses door ID `QuickSand` and its matching Player Start tag for the trip between the two maps. Keep the return start clear of the overlap box. The smaller dust material instance disables storm lightning here.

## Editing the approach

* **Cart tracks** projects the worn trail onto the landscape. `Projection.hlsl` follows the centre line in world coordinates. Edit the sampled centre line in `Trail.json` to change the curve. Moving the decal actor alone only changes the projection bounds.
* **Guide cable** uses the QuickSand atlas. Its posts and sagging spans are a single mesh with two breaks. The cable and loose scree have no collision. Larger pieces have individual box components that travel with their actors.
* **Cableway** uses the existing QuickSand wheel, winch, waylight and flag meshes. The lamp glass and brass use a local material so the other level retains its original lighting.
* **Sandstone** uses Deep Heremus rocks. Keep the approach to the yard and the walkable sand west of the wheel clear.

The original concept and an Unreal capture are in `ConceptArt/DeepHeremus`. The source positions are in `Trail.json`. Blender 5.2 runs `Bend.py` to build the FBX. Unreal 4.27 Python runs `ImportBend.py` then `ProjectBend.py` to create missing local assets. Existing materials are left intact. The level already contains the assembled route.
