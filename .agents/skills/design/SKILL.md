---
name: design
description: Visual design and game feel for JAPOW. The Devin session should follow it.
---

## ⭐ PRIMARY PRIORITY: Snow-First Design

**Snow is the #1 priority of JAPOW.** Every look and feel decision serves how deep Japanese powder looks, sinks, floats, sprays and stays carved. Primary technical reference: [`docs/snow-physics-research.md`](../../../docs/snow-physics-research.md) (real snow science, weather-to-physics presets, *Steep* and AAA snow tech, T4 architecture). Read it before any snow, terrain, particle or audio work.

- **Key numbers (from the research doc):** Furano Dec–Mar normal ~26:1 snow-to-liquid ratio = **under 40 kg/m³**; JMA ~**50 kg/m³** at −6 °C and below. Champagne cold-smoke (−15 °C, 60% RH) **35–45 kg/m³**, plumes 4–6 s; Hokkaido blower (−8 °C, 75% RH) **45–70 kg/m³**, plumes 3–4 s; settled/wind-packed (−6 °C, 35 km/h) 90–140 kg/m³; heavy coastal/wet (−1 °C, 95% RH) **180–300 kg/m³**, large clumps, plumes < 1 s. **Density (kg/m³) and liquid water content % are separate variables**: dry powder is ~0% liquid water.
- **Studio pipeline:** **Phase 1: Bare Snow Gym (Whitebox)** (one plain ~400 m slope; no menus, tricks, outfits, HUD or full mountain) → **Phase 2: 60-Second Hokkaido Vertical Slice** → **Phase 3: Full Backcountry Bowl & Polish**. Nothing past Phase 1 until the Snow Gym passes the Snow Gate.
- **Four isolated snow subsystems (one stacked PR each), all centered on `SnowField`:**
  1. **`SnowField` (Data Layer):** grid/render-target of depth, density (kg/m³ from `tempC`, `humidityPct`, `windKph`, riming), liquid water content % (separate from density), crust strength, and runtime deformation (sunken trench + mass-conserving raised berms). Verify with a debug heatmap.
  2. **`SkiSnowSolver` (Physics):** fixed-timestep 60–120 Hz tip/waist/tail solver querying `SnowField` for sink damping, displacement planing lift (porpoise bounce), edge hold and lateral drag. Verify with force-vector overlays and live sliders.
  3. **`SnowRenderer` (Visuals):** runtime tessellated heightfield displacement (*God of War Ragnarök*, *Horizon: The Frozen Wilds* persistent trails), stylised shadow shapes in trenches (deep black to dark crimson in the anime look), micro-glint sparkle, wet vs dry roughness.
  4. **`SnowFX` + `SnowAudio` (Feedback):** two-tier GPU compute particles (ballistic chunks + lingering volumetric cold-smoke plumes that white-room the lens) and surface-reactive audio, all reading `SnowField` density.
- **Snow Gate:** before Phase 2, attach a side-by-side Snow Gym clip of the exact same carve in **Champagne Cold-Smoke (−15 °C, 60% RH, 35–45 kg/m³)** vs **Heavy Coastal/Wet (−1 °C, 95% RH, 180–300 kg/m³)**, showing visibly distinct sink depth, porpoise rebound, trench/berm profile, and plume hang time vs heavy fast-dropping clumps.
- ***Steep* (2016) benchmark.** Keep: massive vertical scale and chutes, rider mass/momentum, dynamic wind and surface audio, and an optional first-person GoPro camera mode next to the primary 8mm handheld ski-filmer cam. Beat: no hard white plane with 2D decal tracks, no sparse alpha-smoke puffs, no flat grey shadows, no floating arcade `+140 X3` score HUD.
- **Cross-platform friendly:** Jory also tests on a 16 GB Apple Silicon MacBook as well as the Windows NVIDIA T4 VM. Where compatible with the Windows/Xbox GDK target, keep core graphics cleanly cross-platform (Metal/Vulkan/DX12 via Godot 4 or wgpu/SDL3) and working memory under ~4–6 GB.

## Direction: bold black and red Japanese anime style

**Art direction update (20 Dec 2026):** JAPOW is still a **serious backcountry skiing game**: EA Skate-style skiing, *Steep* big-mountain scope, ski-film feel (framed and filmed like a real ski film from a crew like Poor Boyz or Matchstick), Japanese powder. It is not a cartoon joke game. The look is now a **bold black and red Japanese anime style** instead of the earlier pale blue-white 8mm/16mm film look. Full bible: [`docs/art-direction.md`](../../../docs/art-direction.md). Use the engine chosen in Phase 0.

- Anime rendering: sharp ink outlines, cel shading with hard-edged shadow shapes, deep black shadows, crimson/red accents, rim light and lighting, dramatic anime shading, high contrast.
- Color: black, deep charcoal and crimson red in shadows, sky, trees in shadow, accents and post-processing. **Snow stays readable:** snow can stay white or light where needed so trenches, berms, tracks and powder spray are always visible. Snow must never disappear into red.
- Trees: Hokkaido birch glades and snow-loaded trees, drawn with ink outlines and cel shading, fading into dark or red-tinted mist. Instanced.
- Villages: small Japanese mountain villages in the valley below the backcountry bowls and hits: wooden houses, utility poles, cedar forest, overcast valley, in the same anime style.
- Snow: cold, dry blower powder. Visible spray on turns, face-shots that cover the lens, tracks that stay carved into the surface. Real 3D snow, not flat drawn shapes.
- Light and weather: storm days with low visibility, bluebird days, alpenglow, all graded toward black and red while keeping snow readable.
- Cameras: handheld-feeling follow cam, telephoto long lens, POV.
- Title and transitions: the approved key art look for the title screen (JAPOW across a sideways hot dog at the top, DEVIN at the bottom, plush Devin otter, Mount Fuji, red rising sun); a red rising sun motif for ski-film segment cuts.
- HUD: minimal and quiet, so the mountain reads. Monospace numbers if any.
- References (not committed to the repo): the approved key art, the black and red anime gameplay concept with the otter on two skis, and [this dark high-contrast anime video](https://x.com/tetsuoai/status/2134417211997737068).
- Placeholder art is fine in Phase 1. Fun and snow come first; the anime look starts in Phase 2.

## The skier: Devin as a plush otter

The main character is **Devin, as a plush otter**, matching the approved key art: a stuffed plush otter with tan-brown fur, a cream-white muzzle and chest, a black nose, whiskers, small dark eyes and ski goggles. It **skis on two separate skis and holds ski poles. Never a snowboard.** It moves like a serious, weighted skier.

## Optional outfit picker (with cloth physics)

Optional clothing can go on the plush otter if it still reads clearly as the otter. Offer a kit picker, and give every kit wind/spring cloth physics so jackets, hoods and baggy pants ripple and snap in high-speed powder turns and big airs. The default look is the plush otter as in the approved key art.

1. **Hokkaido backcountry baggy:** burnt-orange oversized gore-tex shell jacket, baggy dark snow pants, goggles, helmet or beanie.
2. **Old-school 80s/90s hot-dogger:** vintage color-blocked neon/teal/magenta/yellow one-piece snowsuit or retro racing shell, headband or pom beanie, retro wraparound or glacier shades, loud retro ski graphics.
3. **Additional swappable shells and kits:** for example a muted olive or navy Japanese backcountry shell.

## Graphics upgrades (beat sterile arcade park ski games)

Flat white snow, an empty blue gradient sky, tiny flat puffs, a rigid skier, a locked camera and neon HUD boxes are the baseline to beat. On the T4:

1. **Volumetric deep powder, readable in the anime style:** deep persistent heightfield trenching (waist-deep S-turns); stylised cel-shaded shadow shapes in snow crevices that stay clearly separate from the lit snow; micro-glint crystal sparkle; thick lit volumetric powder plumes that wash across the lens on face shots.
2. **Volumetric Hokkaido atmosphere in black and red:** layered height fog and mist tinted dark and crimson, ink-outlined birch trees fading into haze, drifting wind-blown snowfall with depth parallax, dramatic red light shafts. Never a flat blue gradient sky.
3. **Real ski-filmer camera and anime post stack:** follow-lag, subtle handheld filmer shake, speed-driven FOV breathing, shallow depth of field (distant villages and peaks softly blurred), ink outlines, cel shading, deep blacks, crimson grade that keeps snow readable.
4. **Cloth, fur and weighted IK style:** dynamic wind flutter on any outfit, plush fur reacting to speed and spray, smooth IK hand-to-ski grab blending, loose pole posture, weight shifts. Never rigid snap-to-pose canned animations.
5. **Near-HUDless film UI:** no neon arcade HUD boxes or giant pop-up trick banners during gameplay. A minimal readout, or zero HUD in filmer mode, so every frame looks like an anime ski-movie still.

## Check before you open the pull request

1. Take screenshots of: the title card, the test slope, a powder turn with spray, a birch-glade face-shot, a trick in the air, a landing, touring with skins, turbo on, a view down to the village.
2. Look at each one at full size. Fix anything misaligned, clipped, low contrast or unfinished, anything that breaks the black and red anime style, and any frame where the snow, tracks or powder spray are hard to read.

## Mood & Anti-Reference: Serenity, Not a Race

- **Core mood: serenity.** JAPOW is quiet, unhurried, and meditative—never a frantic downhill race. No countdown timers, no slalom gates, no arcade speed-rush HUD, no screaming announcer energy.
- **What the silence feels like:** Muffled deep-snow quiet, soft wind through pale Hokkaido birch trees, the rhythmic scrape of climbing skins on a ridge, standing still at the top watching snow fall over a quiet Japanese mountain village in the valley below, then dropping in on your own time and floating through bottomless powder.
- **Explicit anti-reference (what JAPOW is NOT):** [This downhill snowboarding browser racer](https://x.com/MatejKnopp/status/2134039314384183361) (quoting `@Leo_Elory`'s downhill racer). Do **not** build a twitchy downhill race or a sterile arcade park run. Flow, solitude, powder float, and calm style always beat speed-running.


## GPU Snow Particle Physics & Fluid Porpoise Mechanics (NVIDIA T4)

- **Fluid, never a solid floor:** Model deep Hokkaido powder as a fluid layer (1.0–1.5 m of cold-smoke snow over a firmer base). Skis must **sink** into the snow depth based on speed and weight, build cushioned sideways resistance when banking into a turn, and **spring-pop back up ("porpoise")** into weightless float as the player unweights into the next turn.
- **Two-tier GPU snow particle simulation (compute shaders on the T4):**
  1. **Physical snow chunks & sluff (50k–150k GPU particles):** Spawned directly from ski edges proportional to `edgeAngle × speed × snowDepth`. Real mass, gravity arc, aerodynamic drag, curl-noise wind turbulence, and terrain collision so displaced snow cascades downhill as real sluff and settles back onto the slope.
  2. **Volumetric cold-smoke plumes:** Dense, self-shadowed blower clouds that explode off the ski tips, swallow the skier's chest and goggles, linger in the birch trees for seconds, and briefly **white-room the camera lens** with snow flecks on deep turns.
- **Real 3D heightfield trenching + raised berms (never 2D decals):** Boots punch real 3D post-holes during bootpacking, and skis carve waist-deep 3D trenches while pushing displaced snow upward into soft raised berms along the outside of every S-turn. Crossing old tracks or skin tracks must be felt in the physics.
- **6 live debug sliders (Phase 1):** Expose `snowDepth`, `planingLift`, `sinkDamping`, `lateralDrag`, `turnRebound`, and `tipDiveThreshold` in the live debug menu so the exact porpoise bounce can be tuned live with an Xbox controller and saved with Copy Values.
- **Earn the drop-in:** Never jump-cut from bootpacking/touring into skiing. Give topping out a quiet 2-second beat—clicking into bindings with wind blowing cold smoke across the tips overlooking the Hokkaido valley—before pushing off.
- **Second explicit anti-reference (flat decal snow):** [This Bridger Bowl bootpack/ski clip](https://x.com/JeffHurray/status/2134158934625681650). Do **not** let the skier slide on top of a hard plane, stamp flat 2D grey track decals, emit faint disappearing mist puffs, or jump-cut the clip-in.
- **Fall-line rhythm & body separation (not ice skating):** Skiing is a rhythmic dance across the **fall line** (the steepest downhill gradient), never steering a rigid box on ice. Pointing skis down the fall line accelerates with gravity; arcing across the fall line loads the skis into deep snow, compressing the skier and scrubbing speed in a cushioned powder splash; unweighting triggers the rebound pop back across the fall line into the next linked turn. Keep the skier's **upper body quiet and facing down the fall line** while legs, hips, and skis swing underneath with subtle pole-plant timing—fluid S-turn rhythm, zero rigid snap turning.


## Audio & Calm Japanese Music

- **Music:** sparse, meditative **Japanese ambient** in the ***Kankyō Ongaku* / Hiroshi Yoshimura** aesthetic: soft procedural/synth koto, shakuhachi breath accents, warm analog pads, gentle pentatonic motifs. No copyrighted tracks, no hype EDM or rock.
- **Dynamic mix:** the music gently ducks into muffled snow silence, birch-tree wind and ski-edge/powder acoustics during deep turns and white-rooms, then swells softly on ridge traverses, pauses, skinning and the drop-in beat. Surface sound follows `SnowField` density and wetness.
