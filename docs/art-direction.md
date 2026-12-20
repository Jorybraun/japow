# JAPOW Art Direction Bible

*The visual target for JAPOW: a serious Japanese backcountry skiing game, drawn in a bold black and red Japanese anime style.*

**Art direction update (20 Dec 2026):** Jory wants JAPOW to stay a **serious skiing game**, "but with like sick anime black and red anime style". This replaces the earlier quiet, pale blue-white 16mm ski-film direction wherever the two conflict. The ski-film *feel* (camera, framing, scale, seriousness) stays; the *look* is black and red anime.

**Read this with:** [`PROMPT.md`](../PROMPT.md) (build order and systems) and [`docs/snow-physics-research.md`](snow-physics-research.md) (snow science and rendering). **Priority rule:** snow is still the #1 priority. This bible decides how that snow, and everything around it, *looks*. It applies from **Phase 2 (the 60-second vertical slice)** onward. The **Phase 1 Snow Gym stays whitebox** (plain grey/white), so art never slows down getting the snow to feel right.

**References** (the image files are not committed to this repo; ask Jory for them if needed):

| Reference | What it shows | Use it for |
| --- | --- | --- |
| Approved key art | JAPOW written across a sideways hot dog at the top, DEVIN at the bottom, the plush Devin otter with ski goggles sitting in front of Mount Fuji and a red rising sun, snowy birch trees around | The character's identity and the title/poster look |
| Black and red anime gameplay concept | The plush Devin otter skiing on two separate skis with ski poles through a snowy forest, Mount Fuji behind, deep black shadows, crimson lighting, sharp ink outlines | The in-game look |
| Style reference: [dark high-contrast anime video](https://x.com/tetsuoai/status/2134417211997737068) | Sharp ink linework and dramatic shading | Linework, contrast and drama, not the setting |
| Earlier concept plates 01–04 (listed in older versions of this bible) | Pale birch glade lighting, human skier outfit sheets, backcountry landmarks | Environment, birch bark and landmark *shapes* only. Not the palette, and not the main character |

These references are **AI-generated mood references, not final assets**. Match their style, proportions and mood.

---

## 1. Visual pillar: serious skiing in bold black and red anime

**One sentence:** a serious backcountry ski run through deep Japanese powder, drawn like a dramatic black and red anime frame: sharp ink lines, deep black shadows, crimson light, and snow that stays readable.

**JAPOW stays a serious skiing game.** EA Skate-style skiing, the big-mountain scope of *Steep*, filmed like a real Poor Boyz / Matchstick ski movie with Warren Miller scale, in Japanese powder (zones like Niseko and Asahidake). The anime style is a rendering and art style, not a comedy or cartoon-joke tone.

**Rules that follow from the pillar:**
1. **Bold black and red anime.** High contrast, sharp ink outlines, deep black shadows, crimson/red accents and lighting, dramatic anime (cel) shading.
2. **Snow stays readable.** Snow can remain white or light where needed, so trenches, berms, tracks, pillows and powder spray are always visible. Put the black and red styling in the shadows, sky, accents and post-processing. **Snow must never disappear into red.**
3. **Serious, not slapstick.** The skier is a plush otter, but it skis with real weight, balance and style. No gag physics, no comic sound-effect text.
4. **Tactile.** Snow has weight and volume: pillows, drifts, trenches with real walls, clumps on branches. The anime shading stylises these shapes; it never flattens them into decals.
5. **Snow-heavy.** Snow sits on everything: branches, roofs, signs, rocks, the otter after a face-shot. Bare ground or bare rock is rare.
6. **Serene, not racing.** No gates, timers, banners or resort signage. No arcade score pop-ups.

---

## 2. Colour & light palette: black, crimson, readable snow

Starting values sampled from the black and red gameplay concept. Tune them in the F5 debug menu; keep the family.

| Role | Hex | Notes |
| --- | --- | --- |
| Ink outlines / deepest shadow | `#0E0001` – `#13090B` | Near-black ink lines and the darkest shadow shapes |
| Deep shadow, red-black | `#280A0A` | Shadow sides of trees, rocks and terrain folds |
| Dark mid-tones | `#271D26` | Foreground rocks, shaded snow in the concept; keep gameplay snow lighter than this |
| Crimson shadow / red-lit snow in the concept | `#5C2123` – `#7C3336` | Red light falling across the slope in the concept; in game, use it for shadows and accents, not for the whole snow surface |
| Crimson accent / lit red | `#AB4A4C` | Rim light, sky glow, accents |
| Deep red sky | `#2E0300` – `#500C0D` | Sky and distant atmosphere, dramatic and dark |
| Readable snow | white to light grey | Lit snow surfaces, trench walls in light, spray and plumes; light enough that tracks read clearly |

**Lighting setups:**
- **Crimson dramatic light (default anime look):** a low red sun or red sky light, strong rim light on the otter and spray, deep black shadow shapes, ink outlines.
- **Dark storm / low visibility:** darker, heavier blacks, red glow in the mist, snow still readable by contrast against the dark surroundings.

**Snow shading rules:**
- Snow shadows are **hard-edged, stylised shapes** in deep black to dark crimson, clearly separated from the lit snow. Flat grey shadows are a fail.
- Lit snow stays white or light, with sparse micro-glint sparkle; no plastic specular sheen.
- Wet/heavy snow is slightly darker and glossier; cold dry powder is brighter and more diffuse. Drive this from the `SnowField` moisture value, without losing readability.

---

## 3. Camera & anime post-processing

**Primary camera: handheld ski-filmer follow cam** (called the "8mm filmer cam" elsewhere in `PROMPT.md`; same camera, now graded in the black and red anime style).
- Filmed from a riding partner behind or beside the skier, **low, around hip height**, so trench walls, berms and powder spray **loom overhead** and the snow feels deep.
- Follow-lag and subtle handheld shake, speed-driven FOV breathing, look-ahead into the turn.
- Shallow depth of field: distant forest and peaks fall off into dark or red-tinted fog.
- Framing keeps the ski-film scale: the skier small in a big mountain landscape on traverses; close and low in deep turns.

**Optional camera: GoPro first-person POV** (Phase 3). Wide lens, leaning into the fall line, bump shake, ski tips visible. Same grade.

**Anime post stack:**
- **Ink outlines** on the otter, trees, rocks, terrain edges and snow features, sharp and clean.
- **Cel shading** with a small number of hard-edged tone steps.
- **Deep blacks** and a **crimson grade** in shadows, sky and accents.
- Light vignette is fine.
- White-room face-shots: spray covers the lens, then clears. The spray stays light and readable.
- The old 16mm grain, halation and gate weave are no longer the target.

**UI:** near-HUDless. At most a minimal readout in a small corner. Zero HUD in filmer mode. No neon boxes, no trick banners, no score multipliers floating over the skier.

---

## 4. Character rules: Devin as a plush otter

- **Who:** the skier is **Devin, as a plush otter**, matching the approved key art. Jory: "That's the exact animal thing I want skiing."
- **Look:** a stuffed plush otter with **tan-brown fur**, a **cream-white muzzle and chest**, a **black nose**, **whiskers**, **small dark eyes**, and **ski goggles**.
- **Gear:** it **skis on two separate skis and holds ski poles. Never a snowboard.**
- **Style:** rendered in the same black and red anime style (ink outlines, cel shading, red rim light) while staying recognisably the plush otter from the key art.
- **Movement:** serious, weighted skiing with real fall-line rhythm, body separation and pole plants (see `PROMPT.md`).
- **Snow on the rider:** after face-shots, snow sticks to the fur and goggles, then sheds.
- **Optional outfits:** clothing from the outfit picker in `PROMPT.md` (for example the burnt-orange Hokkaido baggy shell or the 80s/90s retro hot-dogger kit) can be optional clothing on the plush otter, as long as it still reads clearly as the otter. The default look is the otter as in the approved key art. Older outfit sheets showing a human skier no longer define the main character.

---

## 5. Trees & environment rules

- **Japanese white birch (*shirakaba*) groves:** slender pale trunks with peeling bark (`#E6E1D6`) and dark horizontal lenticels (`#3A3530`, `#7C654B`), slightly **crooked and bent by snow load**, branches sagging under snow. Irregular natural spacing, clustered, with open lanes a skier can link turns through.
- **Snow-laden cedars and spruces:** dark muted needles (`#2C3E35`) mostly hidden under thick snow caps; conical silhouettes fading into fog, drawn with ink outlines and cel-shaded shadow shapes.
- **Snow terrain:** rounded pillows over buried rocks and logs, wind-sculpted drifts, gullies. Untouched snow is smooth and soft; ridden snow shows real-depth trenches and berms from `SnowField`.
- **Fog layering:** at least three depth layers (near clear, mid mist, far haze) so the forest recedes. Fog density can rise with weather presets.
- **No** generic Christmas-tree pines in rows, no bare brown ground, no saturated green.

---

## 6. Japanese backcountry landmarks

Subtle, weathered, half-hidden. They reward looking, they are never the subject of the shot. The red rising sun and Mount Fuji belong to the key art and distant backdrops.

- **Weathered dark-cedar mountain hut** at the runout, half-buried in deep snowdrifts, thick snow on the roof, a **faint warm window glow**. A quiet end-of-run resting point.
- **Snow-capped wooden trail post**, old and grey, with a small carved marker. No modern metal resort signs.
- **Distant weathered vermilion *torii*** gate, **barely visible through birch forest mist**, faded and snow-capped.
- **Never theme-park clichés:** no giant torii in the foreground, no pagodas, no cherry blossoms, no lanterns lining the run, no Japanese text overlays, no extra mascots in the environment (the plush Devin otter is the skier, not scenery).

---

## 7. Asset sourcing & pipeline plan (for Devin)

Nothing here is required for the Phase 1 Snow Gym. Start it for **Phase 2**, and ask me before using any paid generation service or downloading assets with unclear licences.

### 7.1 Characters → `assets/characters/`
- Build a **rigged `.glb` plush Devin otter** (enough bones for body motion, arms holding poles, legs on two separate skis, and IK grabs), plus optional swappable outfit meshes if outfits are added.
- Source options:
  1. **Image-to-3D** from the approved key art and the black and red anime gameplay concept (Tripo3D, Meshy or Rodin), then clean up topology, UVs and scale in Blender.
  2. Model or sculpt the plush otter and its ski gear (goggles, two skis, poles) in **Blender** and rig it there.
- Animations: ride/carve, tuck, pop, grabs, landing absorption, slam/ragdoll blend, skinning. Compare against the trick reference frames in `references/tricks/`.
- Scale: keep the otter's proportions from the key art and size its skis and poles to fit it. Ask me if the scale relative to trees and terrain looks off.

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
  characters/      devin-otter.glb, optional outfit meshes, animations/
  environment/     birch/, cedar/, props/ (hut, trail post, torii)
  materials/       snow/, birch-bark/, cedar-wood/
  terrain/         hokkaido-dem-*.png (16-bit)
references/art/    approved key art and anime gameplay concept (when added)
docs/              art-direction.md, snow-physics-research.md
```

---

## 8. Art review gate (Phase 2 vertical slice)

Before calling the vertical slice done, capture stills from the follow cam and check:
- [ ] The frame reads as bold black and red anime: sharp ink outlines, cel shading, deep black shadows, crimson accents and lighting.
- [ ] Snow, trenches, berms, tracks and powder spray are clearly readable; the snow has not disappeared into red.
- [ ] The skier is the plush Devin otter from the key art, on two separate skis with poles, never a snowboard.
- [ ] Birch trunks read as white birch (peeling bark, dark lenticels), bent and snow-laden.
- [ ] Fog gives at least three depth layers.
- [ ] Ink outlines are sharp and clean, and shadow shapes are hard-edged, without muddying the snow.
- [ ] HUD is absent or a minimal readout; no score pop-ups.
- [ ] Landmarks are subtle and half-hidden; nothing theme-park.
- [ ] Side-by-side with the black and red anime gameplay concept, the style, palette and mood match.

---

## Notes on the earlier concept plates

- The earlier plates 01–04 were made for the pale 16mm direction. Plates 02 and 03 show a human skier in outfits; they no longer define the main character, which is the plush Devin otter.
- Use plate 01 only for birch bark and tree spacing, and plate 04 only for landmark shapes. Take palette and lighting from the black and red references above, and pillow and trench depth from the snow research doc.
