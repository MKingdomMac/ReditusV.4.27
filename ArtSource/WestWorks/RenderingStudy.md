# Octopath Traveler II · A production study for Reditus

[Open the interactive field guide](FieldGuide.html) to scrub boost and camera keys, search the 201 data tables by field, compare sequence tracks, and inspect the foliage mix by map. It runs offline.

## What was measured

I read the local Windows installation in D drive's Games folder. The 3,820,643,509-byte main package has 368,753 file entries, including **180,104 asset packages and 1,039 map packages**. Supporting payloads account for much of the difference. Map counts include sublevels, development content and variants. A package count is neither a player-visible count nor a draw-call estimate.

This is a study of the shipped build. **Measured** means a serialized field, key, exported class or reference in those files. **Interpretation** means the likely role of those pieces. **For Reditus** is my own design. The cook omits editor graphs, many inherited defaults, source code, authoring tools, in-game overrides and some timing context. The report does not establish which branches ran during a specific playthrough. It contains technical observations, aggregate counts and original guidance. Game art, dialogue, animation frames, audio and levels stay in the installation.

## 1 · What happens when BP rises

**Measured.** There are eleven dedicated boost sequences. Every one has a BattleSequencePointLight, a PointLightComponent, an emitter, transforms, a light color track and seven scalar tracks. The transitions, holds and returns to zero are distinct assets. The battle manager also has functions to check eligibility, set boost mode, add a point, and play boost and count-up sounds. A boost is a gameplay state with a presentation layered on top.

The float channels store a 60,000/1 tick rate. The sequences specify 30 display frames per second. Times below convert the stored channel ticks to seconds at unit playback speed. The display rate does not cap the whole game at 30 fps. Intensity and radius are authored values. Exposure, light units and attenuation settings can change what those values look like.

| Change | Authored intensity keys in order | Light radius | Color in linear RGB, rounded |
| --- | --- | ---: | --- |
| 0 → 1 | 0 at 67 ms, 50,000 at 100 ms, 300 at 433 ms | 1,500 | 1, .038, 0 |
| 1 → 2 | Same three key values and times | 2,000 | .616, .600, 0 |
| 2 → 3 | 0 at 67 ms, 50,000 at 100 ms | 3,000 | 0, .216, 1 |
| 1 hold | 300 → 100 → 300 at 0, 1.667 and 2.667 s | 1,500 | 1, .216, 0 |
| 2 hold | 300 → 100 → 300 at the same times | 2,500 | .616, .600, 0 |
| 3 hold | 1,200 → 100 → 1,200 at the same times | 5,000 | 0, .216, 1 |
| 3 → 2 | 0 → 50,000 → 300 | 3,000 | .617, .604, 0 |
| 2 → 1 | 0 → 50,000 | 2,000 | 1, .038, 0 |
| 1 → 0 | 100 just before start, 500 at .40 s, 0 at 1.40 s | 1,500 | 1, .216, 0 |
| 2 or 3 → 0 | 100 just before start, 500 at .233 s, 0 at 1.40 s | 3,000 | respective hold color |

Where a third key is absent, a later falloff cannot be read from that track. A transition to a different sequence can change the evaluated value. In the first rise the other tracks include specular scale 0, falloff exponent 3, soft source radius 200, shadow bias .5 and shadow resolution scale .2. A keyed property can be inactive in a particular light mode.

**Four independent contributors**

1. A world light can illuminate nearby geometry. Level three changes the area of influence as well as the sustained intensity. Raising the peak alone would miss much of the effect.
2. The three boost particle systems contain 6, 11 and 12 sprite emitter objects. Level one's finish asset contains 8. Emitter counts include authored components, with no claim that every emitter is enabled simultaneously.
3. The character master references a bottom-up boost function, a blink input and separate day and night offsets. The player selection color curve goes from white at 1 to white at 5 after .3 s and back to 1 by 1 s. Alpha stays at 1. That selection curve is distinct from the scene light.
4. The environment parameter collection exposes BoostEnvDarken and BlinkIntensity, both default 1. It also carries character time color, lantern rim, enemy rim, sky, wind, shadows and time-of-day controls. This supports a coordinated change to the surroundings. The actual runtime darkening amount and its recipients are unresolved.

**For Reditus.** Make an effect component follow the sprite's chest socket. On a confirmed level change cancel the prior transition and give the new one a generation number. Drive one pooled point light, a sprite dynamic material, and a particle component from the same playhead. Increase reach across levels. Use a short amber pressure flash, a warm brass hold and an electric blue high-pressure state appropriate for machinery. Set exposure first, then fit peak brightness to keep the face and the ground visible. A small reduction in environment brightness can isolate the subject. Exclude HUD and text. Only the latest transition may start its loop. Clear the light, sprite parameters, sound and environment modifier on cancel, skip, interruption, actor loss and battle exit. Keep spending BP in the gameplay system so skipping a shot cannot spend it twice.

## 2 · Camera movement and depth

**Measured.** The battle camera initialization table has three named records. Coordinates are local build values in Unreal units. Angles are pitch, yaw and roll in degrees. All rows store a field of view of 31.89 and current aperture of .4. A CineCamera can recompute field of view from its filmback and focal length. These fields describe a preset, not a verified final lens.

| Preset | Start XYZ | Rest XYZ | Rest angles | Focus distance | Focal length |
| --- | --- | --- | --- | ---: | ---: |
| Near | −4500, −610, 430 | −3800, −560, 430 | −3.009, 16.001, 0 | 3,000 | 63 |
| Far | −4800, −930, 430 | −4400, −870, 500 | −3.000, 16.003, 0 | 3,500 | 65 |
| Eight-person battle | −4800, −930, 430 | −3800, −560, 430 | −3.009, 16.001, 0 | 3,500 | 65 |

The start rotation is approximately −3.134, 16.99, 0 for all three. The near camera advances 700 units along X with a smaller lateral correction. The far camera also rises 70 units. The eight-person setup uses the longer approach and lands at the near position. This is a translation with a small turn, which changes parallax between characters and scenery.

| Curve or function family | What the files contain | Practical reading |
| --- | --- | --- |
| Encounter | Separate move and aim vectors, each 11 keys per axis spanning .33 s. Camera manager functions for encounter and battle-end capture, scene capture and render target assignment. | An independent aim path lets the world travel across frame while the subject stays readable. A cached frame can cover a transition. Exact compositing order is unknown. |
| Wait | Width, depth and rotation timelines, suspend, resume and reset functions. | Give idle movement its own channel. Suspend it when a shot owns the camera. |
| Target | Focus motion from 0 to 1 over .4 s. Return has an extra .125 value at .1 s and ends at 1 at .4 s. | The return can linger briefly. These are blend weights, separate from optical focus distance. |
| Ability | Normal blend reaches 1 at .10, holds through .90 and reaches 0 at 1. Level three reaches 1 at .02 and holds through .98. | A fivefold shorter entry interval makes maximum power feel abrupt. These are curve-domain times. Actual ability duration can rescale them. |
| Break | 0 at start, 1 near .178, .9985 near .337 and 0 at .5. | A readable hold at impact replaces a continuous oscillation. |
| Impacts | A .4 s camera vibration curve, two chromatic aberration variants, a pulse, and separate three-axis damage curves with a dominant .2 s channel. | Keep an impact impulse independent of the base camera. |
| Result | A separate 0 to 1 interpolation over .15 s. | Resolve back to a stable frame before showing the result. |

**Exploration.** The maps contain 2,508 camera lock triggers across 208 packages and 1,241 holder objects. Trigger properties include axis-specific locks and unlocks. The player camera component has functions for player-position interpolation, lock focus distance, transport-specific focus and encounter updates. This is strong evidence for local framing rules. It does not reveal exact smoothing constants.

**For Reditus.** Establish camera ownership in order of priority, from free follow through region, target, action and cinematic. Compute the rest transform once. Evaluate offsets from that rest transform each frame to avoid drift. Blend aim and camera translation separately. For manual focus, use the forward projection of the subject's displacement from the camera, clamp to the lens range, and smooth during handoffs. At the mine, frame the portal on entry. Lock only the axis that would expose the back of the set. Restore the previous owner on leaving a volume, skipping a movie, losing the target or fast travelling. Validate at the gameplay resolution with two characters at different depths.

## 3 · Sprites, silhouettes and animation

**Measured.** All 94,999 PaperSprite packages and 18,340 PaperFlipbook packages were read. All sampled baked sprite records across this full pass have six render vertices. That is consistent with two triangles per frame. The PC group has 42,355 sprites, all at .44 pixels per Unreal unit and all using the same default character material instance. One source pixel therefore spans about 2.27 local units before component scaling and projection. Common PC rectangles include 40×78, 40×80, 48×80, 128×128 and 256×128. The big rectangles can contain action space or transparent padding. A frame rectangle is not a measurement of the visible body.

| Folder group | Sprites | With sockets | With at least one non-null extra texture | Flipbooks | Flipbooks with held frames |
| --- | ---: | ---: | ---: | ---: | ---: |
| PC | 42,355 | 25,007 | 39,771 | 6,808 | 5,847 |
| NPC | 22,311 | 328 | 7,927 | 5,562 | 4,736 |
| Event characters | 12,382 | 46 | 1,235 | 3,574 | 2,990 |
| Enemy | 13,486 | 9,675 | 13,226 | 1,369 | 1,355 |

Of the PC sprites, 27,047 bind one additional texture and 12,724 bind two. Some four-slot arrays contain null entries. The planes are commonly named add0 and add1. Naming alone cannot establish each channel's meaning. Socket names include common effects, status effects, blind and damage UI. The socket set can move with the pose. Enemy pixel densities vary, with .44 on 11,831 sprites. Treat large enemies as their own size class.

The character folder has 4,238 texture packages. Only 57 have multiple cooked mip levels and only three explicitly specify nearest filtering. Most use the character texture group and inherit filtering. The absence of a stored filter does not establish a sampler's final value. The main sprite material is masked, two-sided and fully rough. It references screen pixel alignment, a vertex-color shadow gradient, top and bottom colors, time-zone response, lantern and ordinary rim controls, indoor color, boost, eyes, enemy blink and death effects. These references suggest strong local control over sprite readability. They do not demonstrate a blanket outline or a final-screen pixelation pass.

**Animation and data.** In the character folder, 8,996 flipbooks explicitly use 10 fps, 3,643 use 20 fps and 2,652 omit the rate. A five-entry PC flipbook in the sample lasts 23 ticks at 10 fps, or 2.3 s at unit speed. Count the held ticks rather than dividing five by ten. 12,956 character flipbooks use the common character instance, with other instances by equipment and context. There are also 92,797 rows in a custom sprite table and 17,843 in a custom flipbook table. The former includes a source rectangle, extra planes, vertices, socket arrays and a foot pivot. The latter contains FPS, keyframes and material. Do not add these row counts to the asset counts. Some data may describe the same frames.

A 1,207-row character action table has front, rear, left and right lists, looping, height, socket template, speed, footstep timing and icon offsets. A separate 1,268-row character resource table carries an action label, icons, voice IDs, sound timing and battle cursor offset. These records explain how many different costumes and poses can share one action system.

**For Reditus.** Keep one ground-contact pixel fixed through every pose. Build a short idle with longer holds on the resting pose and a quicker transition through the blink. Use more frequent sampling for anticipation and recoil. Add named head, chest, foot and UI sockets. Give sprites a soft contact shadow anchored at the foot. Keep the outline in the art, reserve a small, controllable rim for backlight, and set the sprite's lighting response separately from the floor's metallic response. Test a lateral camera pan and a switch of facing. Feet should stay planted, sockets should follow, and the shadow should stay on the floor.

## 4 · How sequences and dialogue fit together

The build contains 3,336 Level Sequences. Of these, 2,311 are in Battle, 868 in Event, 134 in Level, 16 in Sequencer, six in the UI folder and one in Environment. The field guide lets you compare how many sequences contain a class with how many times that class occurs.

| Evidence | Interpretation |
| --- | --- |
| 865 event sequences have event triggers, 836 have camera cuts, 834 contain cinematic cameras, 832 contain a rich event character, 770 have attach tracks and 715 have a pivot actor. | Author the blocking against a reusable origin and bind or spawn actors for the shot. Attachment lets a subject move with a vehicle or another actor. |
| 691 manual-focus property tracks, 255 focal-length tracks and 102 aperture tracks across Event. | A change of focus is a common independent storytelling tool. The counts describe tracks, so multiple tracks can occur in one sequence. |
| 2,182 battle sequences have event tracks, 2,030 have particle tracks, 1,471 have subtracks, 742 have a point-light component, and 118 contain a cinematic camera. | Many actions can borrow shared effects and the live battle camera. A new lens rig is unnecessary for every move. |
| The rich character class exposes attachment, changing actions and flipbooks, ground adjustment, voice tags, emotion text, footsteps, fade and dither. | A shot can stage a performer and make the presentation follow the pose. Keep the gameplay actor's identity separate from a temporary performer. |

**Dialogue.** There are nine TalkData languages. The English table stores 30,810 records, with type, reset, height, width, names and text arrays. Its type distribution is 27,954 normal, 1,670 anger, 708 thinking and 478 deep thinking. Japanese has 30,807 records. Each of the nine general GameText tables has 18,743 rows. Equal totals cannot guarantee equal keys, so join by stable identifiers. English and Japanese talk voice tables have 14,480 and 14,484 entries. The general voice tables have 17,770 and 18,061 rows respectively, with labels, cue sheets and resources. Those counts do not imply one voice per line.

A balloon opening label function appears in the name tables of 864 event sequences. A message pause function appears in 719. Name presence shows a dependency or available operation, not an invocation count. The talk widget exposes replacement of text tags, bold and italic handling, size calculations, an incremental text counter, text waits, voice playback, next, refresh and clear. The bundle widget exposes event skip recovery, input, resolution and speed changes. Fixed deep-thought text and a separate fade curve are present.

The event registry has 2,751 rows including 906 main, 222 side, 200 party-chat and 34 add-member entries. It stores execution code, map and mission labels, camera locks, encounter triggers and reset, fades, a skip field, time changes and arguments. A 1,011-row sequence registry stores IDs and resource paths. A 967-row event sound table gives start and end music policies and field music. A one-to-one mapping between events and sequences is unsupported.

**For Reditus.** A reliable interaction has five stages.

1. Resolve the event against quest state. Save the current camera owner, input mode, follower visibility, audio state and bindings.
2. Bind the actor by a stable tag and set an anchor transform before playback. Let a sequence director call a dialogue service with a line ID, speaker socket and balloon direction.
3. Resolve localized text, wrap to the safe area, begin voice and reveal text with explicit waits. Pause the sequence at a blocking line while the UI continues on its own clock. First confirm completes the line. The next advances it. Route both input and skip through one owner.
4. Commit rewards and flags in an idempotent gameplay function. A skipped or replayed sequence should never grant a second item. For the well, set a departure flag on the lie branch and suppress her spawn on the next map load. Keep the current performer until that load.
5. On end, skip or interruption cancel pending callbacks, stop the voice, clear transient effects, restore the camera, and return input once. Test a skip during a line, a missing translation, a lost speaker, save/load and repeated interaction.

## 5 · Ground, rocks and vegetation

**Measured.** The cook contains 237 Landscape actors on 222 map packages and 11,876 landscape components. Following assigned material instances to the parent resolves 201 to a fully rough field material, 34 to a second field material and two without an explicit assignment. A no-world-UV option exists. It was not the resolved parent of these 237 actors.

The field family references three ground inputs plus a wall, with color, normals, height, separate scales, distance-dependent pixel adjustment, a world wall gradient, tri-projection masks, layer switching, normal strength, relief, weather roughness, sand sparkle, water sinking, caustics and dithering. Function references show available features. The cook does not say that all those options run on all surfaces.

| Example set | Ground choices | Wall |
| --- | --- | --- |
| Desert A | Sand, harder sand, yellow grass | Cliff |
| Wilderness A | Road, gravel, dark grass | Cliff |
| Mountain A | Stone road, grass, tile | Cliff |

70 of 82 textures in the landscape folder are 128×128. Of those, 61 inherit filtering and have eight mips, five use trilinear and eight mips, and four explicitly use nearest with one mip. Across Environment, 1,868 of 1,946 textures have multiple mips. This is an important difference from the sprite sheets. A scene-wide no-mip setting invites crawling in the distance.

**The organic edges.** The inventory found no PaperTileMap or PaperTileSet root assets. The levels have conventional landscapes, modular architectural meshes, 7,492 spline mesh components, 15,714 decal components and 1,503 instanced foliage components. The shipped files cannot identify an offline tile editor. The visual grid can be built from modules, then interrupted by a second layer of detail.

| Mesh name family | Components | Map packages | Distinct mesh names | Built instances | Middle 80% of local X scale |
| --- | ---: | ---: | ---: | ---: | --- |
| Stone | 484 | 280 | 3 | 59,162 | .95–1.46 |
| Grass | 568 | 246 | 9 | 255,828 | .85–1.00 |
| Debris | 238 | 87 | 5 | 4,198 | 1.00–1.00 |

**How flat grass gets depth.** I checked the positions in representative static mesh buffers. The barley sample has four vertices at the same Y, spanning 123.2 units in X and 160 in Z. That is one flat upright card. The B grass sample has eight vertices spanning 143.6 units in depth. Barley, B and C reference a two-sided, fully rough masked grass material with wind inputs. The mask cuts around the blades and the card arrangement creates depth as the camera moves. Another grass variant includes a flat four-position buffer alongside more detailed buffers. This evidence supports a mix of techniques. It does not establish the active LOD or wind settings in every shot.

**Heremus application.** Each dry tuft uses two offset, angled cards. Their painted silhouettes overlap at the root and separate at the tips. The upright blades use a hard opacity mask and the loose stones use actual faceted geometry. Compare the [ground cover preview](Previews/Scree.png) with the [mill](Previews/Mill.png) at the same approximate viewing angle. These are Blender renders of original Reditus assets.

The counts use NumBuiltInstances on serialized foliage components, grouped by mesh-name substring. They exclude separately placed meshes and runtime spawning. In one desert field there are 171 small stones and 50 medium stones beside 936 clumps of grass. In one mountain field there are 388 small and 15 medium stones beside 2,352 grass instances across five mesh names. A small stone can itself be a cluster. A coarse within-component nearest-neighbor sample gives medians of about 129 local units for stone, 68 for grass and 455 for debris. This sampled up to roughly 48 places per component and excludes neighbors in other components. It is a spacing clue, not an instruction to plant at fixed intervals.

**For western Heremus.** Group small angular shale, hero rocks, dead tufts and sparse dry stems at breaks in slope. Seat rocks into the surface and leave open stretches between groups. Place debris near the mill, never over triggers or the center of the approach. Repeat a few coordinated meshes at varied yaw and size in instanced components. Keep collision and navigation off on decoration. Use irregular rock faces, distinct top and wall projections, restrained foot darkening and occasional chipped edge pixels. Preserve the existing landscape paint names and path. Check close-up, gameplay scale and moving-camera distance. A projection fault needs a shader fix. Coplanar geometry needs the redundant surface moved or removed.

## 6 · Factory art and post-processing

### Which master is shared?

There are 620 packages with a Material root and 2,545 with a MaterialInstanceConstant root in this build. I followed each parent chain for the 25 instances whose names start with `EnvMdrMi_Factory_A`. They resolve to **nine** different materials. Each of these nine cooked parent packages has one Material export and no separate editable expression graph. The stored parameter overrides are visible. Their exact wiring, inherited formulas and authoring comments cannot be read from those overrides.

| Master material | Factory A instances | Where it appears |
| --- | ---: | --- |
| `EnvObjMM_Factory_Duct` | 5 | Standard, gold, stationary gold and alternate-hue ducts, plus the gear |
| `EnvMdrMM_GrdWall_TriPlanarUV_POM` | 3 | Floors A and B and the light variant of A |
| `EnvMdrMM_Grd_ZPlanarUV` | 2 | Battle floors A and B |
| `EnvObjMM_Object_Gradient` | 2 | Base factory and steam-engine cloth |
| `EnvObjMM_Object_Gradient_Dither` | 3 | Half-dither and horizon variants |
| `EnvObjMM_Object_Dither` | 2 | Dither A and B |
| `EnvBdgMM_Anim_Door_Masked` | 2 | Closed and open door |
| `EnvObjMM_Object_TimeZoneLight` | 3 | Windows A and B and the two-sided variant |
| `EnvObjMM_Object_TimeZoneLight_Dither` | 3 | Always-dither and half-dither window variants |

The clearest example of broad reuse is **sprites**. Of 94,999 sprite packages, 93,490 reference `ChrMi_MJSprite`, an instance of `ChrMM_MJSprite`. This measures each sprite's saved default. A component can change its material during play. The landscape parents in section 5 are `LndMM_Field_FullyRough` and `LndMM_Field`.

**How this translates to Heremus.** Share the code for a surface family. For example, the two grass meshes use `MI_WW_DryGrass` under `M_WW_ContactGrass` with a shared player position, an adjustable bend radius and a hard cutout. The terrain uses `MI_Field_HeremusMine` under `M_Reditus_FieldWest`. Its controls cover projection, pixel density, edge variation and slope. A grass change can never alter the rock shader. The [pipe close-up](Previews/PipeDetail.png) shows a third approach, with the reflection bands authored in the atlas so that the bends retain the pixel highlights under different lights.

### Texture and lighting evidence

The Factory A family has 99 static meshes, one skeletal mesh, animation resources, 14 blueprint classes, 25 material instances and 18 textures. Duct starts, ends, repeat sections, posts and valves share materials. The main color and normal are 1024² with 11 mips, stored as DXT5 and BC5. The mask is 512² DXT1 with ten mips. Gold and alternate hue sets use different color inputs. Door parts use smaller maps. The A and B floor sets have 128² color, normal and height textures with eight mips.

The ground and wall master used in the modular kit has tri-planar UV and relief references. One floor instance sets two pixel size parameters to .003, roughness limits to .7 and .8, a dark gray bottom color near .563, white top, a 5,000 gradient scale and zero specular. The .003 measurement has no verified world-unit conversion. The duct master is separate. Ordinary and gold variants share mask and normal inputs. Their metallic bias values are 1 and 5 and normal intensity values 2 and 5. Another variant reaches a bias of 80. **Bias is an input to a graph**, not a physically meaningful metallic value of 80. Channel assignments are unresolved. An example window uses a time-driven light parent with a linear night color of 1.5, .5, 0.

The shipped config enables bloom and sets anti-aliasing to 1, corresponding to FXAA in the local Unreal engine. It disables default auto-exposure, motion blur, lens flare, ambient occlusion and its static fraction. These are startup defaults. Reditus already has several of these settings, with ambient occlusion enabled. Per-camera, volume, scalability and gameplay settings can supersede defaults. There are time-aware color, dark, heat, frozen, pulse and solid post-process materials. The map census includes 150 custom MJ post-process volumes plus three generic ones. Among the custom map volumes, 83 explicitly override vignette to 1, 16 to .5, 13 to .85 and eight to .75. These are stored values, before blending or visibility checks.

Across map packages the component inventory includes 2,158 point, 1,317 spot, 345 sky and 241 directional lights, 342 exponential height fog components, 5,596 time-zone light components, 3,585 time-zone emitter components and 1,518 instances of one time-driven light-beam blueprint. This supports art-directed local shafts and changing light states. Fog alone cannot account for all the beam actors. Post-processing alone cannot produce the stepped reflection painted along a bend.

**For Reditus.** Separate structural iron, copper, exposed brass, paint, rust, wood and glass. Use a short highlight on the illuminated rim, a wider midtone and a dark bounce stripe on the reverse. Run the UV axis along the pipe and carry its cross section through each elbow. Put oxide under leaking collars and at fasteners. Keep exposed metal reflective and rust rough. Break tower and crane silhouettes with structural joints, maintenance fittings and chipped panels. Maintain consistent brick size beside the player. Keep the ruin unpowered. Reserve a warm emissive opening for genuine light sources. Test a neutral setup before tuning orange fog or bloom. A vignette or sharpening pass cannot repair oversized texels, overlapping faces or ungrounded props.

## 7 · The rest of the production structure

The searchable field guide lists the first record's serialized column names and record count for each of the 201 data tables. Fields inherited or absent in the first record may be missing. This is a schema survey, not a dump of records or a recovered program.

| System | Evidence and design implication |
| --- | --- |
| Combat | 5,375 ability records, 659 ability sets, 589 ailment and 159 disease records. Encounter data, party layouts and camera presets are separate. Group related variants around stable IDs and keep audiovisual cues out of damage calculation. |
| World | 228 level, 460 level trigger, 246 field path and 6,642 placement records. Level records contain day, night and darkness music, area and travel information. Placement includes scenario, indoor, gravity, trigger scale, start and end flags and time of day. |
| Story | 58 main-story records, 900 main tasks, 103 substory tasks, 325 next-purpose records and separate lists. Task rows reference labels, icons and travel controls. A quest log can be derived from active conditions while preserving world state separately. |
| NPCs and trade | 4,444 NPC records with text, action, path, relationship and field-command links. 16 field-command records, 1,675 item records, 122 shop-info records, 1,475 shop-list rows and 4,338 purchase entries. Keep catalog, merchant and interaction volume independent. |
| Tutorial | 99 tutorial flag records, 39 tutorial list entries and 196 pages. A Reditus first-Hack prompt can have separate seen and completed flags. Clear the input restriction on confirmed execution and gate the follow-up on core installation. This is a design application. |
| Sound | 37,550 Atom cue packages and 129 cue-sheet packages. The table layer includes 125 BGM records, 1,799 sound-effect records and 3,329 battle-voice records with speaker, target, action, status and event conditions. Keep line localization and audio selection independently addressable. |
| Effects | 1,087 particle systems overall. The effect table has 183 rows with asset, spawn limit, loop, stationary and offset fields. Cap and clean up persistent effects on every exit path. |
| UI | 6,521 UI textures, 345 materials, 144 material instances, 80 fonts and 25 font faces. Menus, balloons and in-world indicators have different scaling and readability needs. Keep post-process coloring off the HUD. |

## Evidence boundaries and checks

I enumerated the main package with UnrealPak, read package headers, identified exports and read selected typed properties in memory. I checked every sprite's baked geometry, extra bindings and sockets, all flipbook frame runs, every Level Sequence's class inventory, all eleven boost light tracks, the camera presets and selected curves, texture metadata, landscape assignment chains, every instanced foliage component and every data table's header. Counts are for this local build. The field guide uses rounded measurements and simple line segments between keys. It does not reproduce the proprietary interpolation or gameplay code.

Further evidence would require a timed capture of a specific battle or event to establish live camera transforms, exposure, playback speed, point light units, transition cancellation and shader composition. The original source, editor-only material graphs, internal tools and artists' exact production steps are unresolved. Parameters and names by themselves cannot prove their runtime use.

