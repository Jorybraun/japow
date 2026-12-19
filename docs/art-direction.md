# JAPOW Art Direction Bible

*The visual target for JAPOW: a quiet, snow-heavy, 16mm Japanese backcountry ski film you can ride.*

**Read this with:** [`PROMPT.md`](../PROMPT.md) (build order and systems) and [`docs/snow-physics-research.md`](snow-physics-research.md) (snow science and rendering). **Priority rule:** snow is still the #1 priority. This bible decides how that snow, and everything around it, *looks*. It applies from **Phase 2 (the 60-second vertical slice)** onward. The **Phase 1 Snow Gym stays whitebox** (plain grey/white), so art never slows down getting the snow to feel right.

**Concept plates** (in [`references/art/`](../references/art/)):

| Plate | File | Use it for |
| --- | --- | --- |
| 01 | [`01-hokkaido-birch-glade-lighting.png`](../references/art/01-hokkaido-birch-glade-lighting.png) | Lighting, fog depth, snow colour, birch bark, tree spacing for the birch glade |
| 02 | [`02-skier-hokkaido-shell-sheet.png`](../references/art/02-skier-hokkaido-shell-sheet.png) | Hero Outfit 1: burnt-orange baggy shell (front, 3/4 carve, back) |
| 03 | [`03-skier-retro-hotdogger-sheet.png`](../references/art/03-skier-retro-hotdogger-sheet.png) | Hero Outfit 2: 80s/90s retro hot-dogger (front, 3/4 air, back) |
| 04 | [`04-japan-backcountry-landmarks.png`](../references/art/04-japan-backcountry-landmarks.png) | Runout landmarks: cedar hut, wooden trail post, distant torii in mist |

These plates are **AI-generated mood references, not final assets**. Match their palette, light, proportions and mood. Don't trace small errors in them (see "Known plate caveats" at the end).

---

## 1. Visual pillar: 16mm Japanese backcountry ski-film serenity

**One sentence:** standing in a silent, misty Hokkaido birch forest at dawn, waist-deep in untouched powder, with a 16mm camera on a friend's shoulder.

**References for the feeling** (mood only, don't copy frames or logos):
- Sammy Carlson's *KAMASE* (Japan powder film): big, soft, weightless powder turns in quiet forest.
- TGR's Hokkaido segments: birch trees, cold flat light, deep blower face-shots.
- *Kankyō Ongaku* (Japanese environmental music, e.g. Hiroshi Yoshimura): the calm, spacious mood of the soundtrack, carried into the image. Lots of empty, soft space; nothing shouting.

**Rules that follow from the pillar:**
1. **Quiet.** No arcade neon, no glowing UI, no score pop-ups, no speed lines, no saturated blue sky. Every gameplay frame should be usable as a ski-film still.
2. **Misty.** Depth comes from layered fog, not from busy detail. Distant trees lose contrast and shift toward the sky colour.
3. **Tactile.** Snow has weight and volume: pillows, drifts, trenches with real walls, clumps on branches. Fabric has folds, wear and thickness.
4. **Snow-heavy.** Snow sits on everything: branches, roofs, signs, rocks, the skier's shoulders after a face-shot. Bare ground or bare rock is rare.
5. **One colour pop.** The world is silver, white, blue and muted green. The **only** saturated colour is the skier's outfit. That is how the eye finds the rider in a white-out.
6. **Serene, not racing.** No gates, timers, banners or resort signage.

---

## 2. Locked colour & light palette

Use these as the grading and material targets. Small variation from weather and time of day is fine; drifting away from this family is not.

| Role | Hex | Notes |
| --- | --- | --- |
| Overcast Hokkaido sky / mist, top | `#DCE4EC` | Brightest sky value, never pure white or saturated blue |
| Overcast sky / mist, middle | `#B8C7D6` | Main fog colour for mid-distance |
| Overcast sky / mist, far haze | `#96AABF` | Horizon and deep fog; distant trees fade to this |
| Sunlit snow crests | `#F7F5F0` | Warm ivory, not blue-white; where halation blooms |
| Powder trench / subsurface shadow, light | `#93B4CF` | Shallow trench walls, soft shadow edges |
| Powder trench / subsurface shadow, deep | `#6E92B2` | Deepest trench and pillow hollows; cold cyan-blue, never grey |
| Japanese white birch bark | `#E6E1D6` | Peeling, papery, slightly warm off-white |
| Birch lenticels, dark | `#3A3530` | Charcoal horizontal dashes on the bark |
| Birch lenticels, warm | `#7C654B` | Ochre-brown patches and peeling edges |
| Cedar / spruce needles under snow | `#2C3E35` | Deep muted green, desaturated; only visible under snow caps |
| **Outfit 1:** burnt-orange Hokkaido baggy shell | `#D95A2B` | Matte, slightly weathered; the hero colour pop |
| **Outfit 1:** charcoal bib/snow pants | `#26292E` | Dark charcoal, matte |
| **Outfit 2:** vintage teal | `#1F9B9C` | Weathered nylon, faded |
| **Outfit 2:** vintage magenta | `#C93B6B` | Weathered nylon, faded |
| **Outfit 2:** muted mustard-gold | `#E0B43B` | Never bright yellow, never glowing plastic |

**Lighting setups** (build both; the vertical slice should show at least the first):
- **Overcast flat light (default Hokkaido day):** soft, directionless silver-blue light, low contrast in the distance, shadows readable only through the cyan-blue subsurface tint in snow hollows. Matches plates 01 (background) and 04.
- **Low golden sun through overcast:** a warm, low sun disc glowing through mist, warm ivory rim on snow crests and birch trunks, long soft blue shadows. Matches plate 01 (sun break) and the sunrise film-burn title idea in `PROMPT.md`.

**Snow shading rules:**
- Shadows in snow are **blue-cyan** (`#93B4CF` → `#6E92B2`), lit by sky bounce and subsurface scattering. Flat grey shadows are a fail (see *Steep* "beat" list in `PROMPT.md`).
- Sunlit crests are warm ivory (`#F7F5F0`) with sparse micro-glint sparkle; no plastic specular sheen.
- Wet/heavy snow is slightly darker and glossier; cold dry powder is brighter and more diffuse. Drive this from the `SnowField` moisture value.

---

## 3. Camera & 16mm analog post-processing

**Primary camera: handheld ski-filmer follow cam** (called the "8mm filmer cam" elsewhere in `PROMPT.md`; same camera, graded as 16mm).
- Filmed from a riding partner behind or beside the skier, **low, around hip height**, so trench walls, berms and powder spray **loom overhead** and the snow feels deep.
- Follow-lag and subtle handheld shake (breathing, footsteps in powder), speed-driven FOV breathing, look-ahead into the turn.
- Shallow depth of field: distant forest and peaks fall off into fog.
- Framing favours negative space: the skier small in a big, quiet landscape on traverses; close and low in deep turns.

**Optional camera: GoPro first-person POV** (Phase 3). Wide lens, leaning into the fall line, bump shake, ski tips visible. Same grade.

**16mm analog post stack** (subtle; if you notice the effect before the scene, it's too strong):
- Fine **Kodak Vision3 16mm** grain, slightly stronger in the mid-tones and shadows.
- **Warm halation** glow around sunlit snow crests and the low sun.
- Soft **gate weave** (tiny frame jitter), very light vignette.
- Cold blue-white base grade that keeps shadows cyan-blue and highlights warm ivory.
- White-room face-shots: spray covers the lens, grain and bloom rise briefly, then clears.

**UI:** near-HUDless. At most a minimal **film-counter** readout in a small corner, styled like a film edge marking. Zero HUD in filmer mode. No neon boxes, no trick banners, no score multipliers floating over the skier.

---

## 4. Character rules

- **Silhouette:** proportional, realistic freeride skier. No chibi, no exaggerated hero proportions, no stiff mannequin.
- **Kit:** oversized baggy shell, baggy snow pants, beanie or hood, ski goggles, compact backcountry backpack, gloves, **wide modern twin-tip powder skis**, poles.
- **Cloth:** real cloth physics. Loose hems, hoods and baggy legs ripple and snap in speed and air.
- **Snow on the rider:** after face-shots, snow sticks to shoulders, chest, goggles and pack, then sheds.
- **Outfit 1, Burnt-Orange Hokkaido Baggy Shell** (plate 02): oversized matte burnt-orange (`#D95A2B`) shell with dropped hem to mid-thigh, worn loose over baggy dark charcoal (`#26292E`) pants, charcoal beanie, amber/dark goggles, black pack. This is the **default outfit**.
- **Outfit 2, 80s/90s Retro Hot-Dogger** (plate 03): vintage colour-blocked one-piece/anorak in teal (`#1F9B9C`), magenta (`#C93B6B`) and muted mustard-gold (`#E0B43B`), retro sunglasses/goggles, striped headband. Fabric is **weathered, faded nylon** with creases; never shiny, never glowing.
- Other kits from the outfit picker in `PROMPT.md` must follow the same rules: muted, weathered, one clear colour family, readable silhouette against snow.

---

## 5. Trees & environment rules

- **Japanese white birch (*shirakaba*) groves:** slender pale trunks with peeling bark (`#E6E1D6`) and dark horizontal lenticels (`#3A3530`, `#7C654B`), slightly **crooked and bent by snow load**, branches sagging under snow. Irregular natural spacing, clustered, with open lanes a skier can link turns through. Plate 01.
- **Snow-laden cedars and spruces:** dark muted needles (`#2C3E35`) mostly hidden under thick snow caps; conical silhouettes fading into fog. Plate 04.
- **Snow terrain:** rounded pillows over buried rocks and logs, wind-sculpted drifts, gullies. Untouched snow is smooth and soft; ridden snow shows real-depth trenches and berms from `SnowField`.
- **Fog layering:** at least three depth layers (near clear, mid mist, far haze) so the forest recedes. Fog density can rise with weather presets.
- **No** generic Christmas-tree pines in rows, no bare brown ground, no saturated green.

---

## 6. Japanese backcountry landmarks

Subtle, weathered, half-hidden. They reward looking, they are never the subject of the shot. Plate 04.

- **Weathered dark-cedar mountain hut** at the runout, half-buried in deep snowdrifts, thick snow on the roof, a **faint warm window glow**. A quiet end-of-run resting point.
- **Snow-capped wooden trail post**, old and grey, with a small carved marker. No modern metal resort signs.
- **Distant weathered vermilion *torii*** gate, **barely visible through birch forest mist**, faded and snow-capped.
- **Never theme-park clichés:** no giant torii in the foreground, no pagodas, no cherry blossoms, no lanterns lining the run, no Japanese text overlays, no mascots.

---

## 7. Asset sourcing & pipeline plan (for Devin)

Nothing here is required for the Phase 1 Snow Gym. Start it for **Phase 2**, and ask me before using any paid generation service or downloading assets with unclear licences.

### 7.1 Characters → `assets/characters/`
- Build a **rigged `.glb` skier** with a humanoid skeleton (enough bones for cloth-driven hems and IK grabs), plus **swappable outfit meshes** for Outfit 1 and Outfit 2.
- Source options:
  1. **Image-to-3D** from plates 02 and 03 (Tripo3D, Meshy or Rodin), then clean up topology, UVs and scale in Blender.
  2. **Mixamo** auto-rig on a base human mesh, with ski gear (shell, pants, pack, goggles, twin-tip skis, poles) modelled or sourced in **Blender**.
- Animations: ride/carve, tuck, pop, grabs, landing absorption, slam/ragdoll blend, skinning. Compare against the trick reference frames in `references/tricks/`.
- Real-world scale: skier about 1.75–1.85 m, twin-tip powder skis about 110–120 mm waist.

### 7.2 Materials & foliage → `assets/`, indexed in `assets/manifest.json`
- **CC0 PBR** snow and birch-bark textures (albedo, normal, roughness, displacement) from **Poly Haven** and **ambientCG**.
- CC0 or clearly licensed birch and cedar/spruce meshes; snow-cap variants.
- `assets/manifest.json` lists every asset: `path`, `type`, `source URL`, `licence`, `author`, `used in`. No asset enters the build without a licence entry.

### 7.3 Terrain → real Hokkaido elevation
- Use **real 16-bit DEM heightmaps** of **Niseko, Furano or Asahidake** from **OpenTopography** or **GSI Japan (Geospatial Information Authority of Japan)** so bowls, gullies, ridges and runouts have real Japanese mountain flow instead of noise hills.
- Process: download DEM → crop the chosen bowl → resample to 16-bit heightmap → import as base terrain → add `SnowField` snow depth and deformation on top. Record the source, resolution and crop in `assets/manifest.json`.
- Check attribution requirements for each DEM source before shipping.

### 7.4 Suggested folder layout
```
assets/
  manifest.json
  characters/      skier.glb, outfit-orange-shell.glb, outfit-retro-hotdogger.glb, animations/
  environment/     birch/, cedar/, props/ (hut, trail post, torii)
  materials/       snow/, birch-bark/, cedar-wood/
  terrain/         hokkaido-dem-*.png (16-bit)
references/art/    01..04 concept plates
docs/              art-direction.md, snow-physics-research.md
```

---

## 8. Art review gate (Phase 2 vertical slice)

Before calling the vertical slice done, capture stills from the follow cam and check:
- [ ] Shadows in snow trenches and pillow hollows are cyan-blue, not grey.
- [ ] The skier's outfit is the only saturated colour in frame.
- [ ] Birch trunks read as white birch (peeling bark, dark lenticels), bent and snow-laden.
- [ ] Fog gives at least three depth layers.
- [ ] Grain, halation and gate weave are visible but subtle.
- [ ] HUD is absent or a minimal film counter; no score pop-ups.
- [ ] Landmarks are subtle and half-hidden; nothing theme-park.
- [ ] Side-by-side with plates 01 and 04, the palette and mood match.

---

## Known plate caveats

- **Plate 01:** birch bark and light are on target, but the snow floor is gentle wind ripples rather than waist-deep pillows. Use it for palette, bark and fog; take pillow and trench depth from the snow research doc.
- **Plate 02:** the middle figure is a carve, not a deep powder turn; spray is light. Outfit, proportions and colours are the reference.
- **Plate 03:** the middle figure is airborne on two skis with poles, not holding a grab. Colours, colour-blocking and weathered nylon are the reference.
- **Plate 04:** the trail post has faint carved marks, not meant as readable text. The torii is a little clearer than "barely visible"; in game, push it further into the fog.
