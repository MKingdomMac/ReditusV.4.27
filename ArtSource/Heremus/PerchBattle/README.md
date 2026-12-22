# Perch battle art

Edit the body and the ground shadow on separate layers in Aseprite. The creature faces right. Preserve the tag names, frame counts, and margins for wide wing poses.

| Aseprite file | Drawing grid | Unreal frame | Tags |
| --- | --- | --- | --- |
| Perch.aseprite | 128 × 128 | 256 × 256 | Idle, Walk, Attack, Hit, Dead |
| PerchWings.aseprite | 170 × 170 | 340 × 340 | Wings |

The drawing grids match the source artwork. In Unreal each mark occupies two by two texels. The original sheet widths, custom wing pivots, attack hold, repeated flap frames, and both stun poses stay in the existing flipbooks. Idle keeps the two unused flash frames at the end of its texture. Only the first eight poses play in battle.

Run `aseprite -b --script Export.lua` from this folder to regenerate all six strips and the review files. Import the PNG strips named T_ into `/Game/Flipbooks/EnemyNpcFlipbooks/SideViewBattler/Heremus/PerchMonger` using nearest filtering and no mipmaps. The GIF is for viewing the poses. The game controls transitions and repeats.
