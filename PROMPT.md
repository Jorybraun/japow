# Devin prompt: JAPOW, a Japan backcountry ski-film game

Paste everything below this line into Devin.

---

You are building **JAPOW**, a native 3D game for **Windows PC and Xbox**, built with Devin on a **Windows VM with an NVIDIA T4 GPU** using Devin's **XBOX Development** plugin. It is EA Skate's expressive, physics-driven, skill-based feel, set in Japanese backcountry powder, in the big-mountain scope of *Steep*, made to feel like a real ski film from Poor Boyz Productions or Matchstick Productions, with Warren Miller's sense of scale. The player scouts a mountain, skins or drops into a zone, skis deep powder, throws real backcountry tricks, films the line, and cuts the footage into a ski-film segment.

I don't know how to build games. I do know what this should feel like. Treat my descriptions below as the vision, translate them into proper game-dev terms where needed, and keep my idea intact.

## ⭐ PRIMARY PRIORITY: Snow-First Architecture (read this before every other section)

**Snow is the #1 priority of JAPOW.** The snow is the game: how deep Japanese powder looks, sinks, floats, sprays, sounds and stays carved. Every other system (tricks, touring, terrain, cameras, outfits, menus, scoring, film editing) is built *on top of* the snow and reads from it. If a choice trades snow quality for anything else, snow wins.

**Primary technical reference:** [`docs/snow-physics-research.md`](docs/snow-physics-research.md). Read it in full before Phase 0 planning and again at the start of every snow PR. It holds the sourced snow science, the weather-to-physics preset table, the *Steep* / AAA snow-tech findings, and the T4 architecture recommendations. Every snow number in this prompt comes from that doc; if this prompt and that doc ever disagree on a number, the doc wins and tell me.

Key facts from the research doc to build from:
- **Real Hokkaido snow is very light:** Furano's December–March normal snow-to-liquid ratio is about **26:1**, which is **under 40 kg/m³**. The JMA table gives about **50 kg/m³** at **−6 °C and below**.
- **Density and wetness are two separate variables.** "Water %" as density ÷ water density (50 kg/m³ ≈ 5%) is **not** liquid water content. Dry powder has essentially **0% liquid water**; snow only turns moist/wet near 0 °C (15–25% liquid water is slush). Keep them as separate fields everywhere.
- **Powder lift is displacement, not an air cushion:** skis plane by compressing and displacing snow volume, so resistive force and porpoise rebound scale with speed, snow depth and density.
- **Weather presets (design starting values from doc §1.7):**

| Preset | tempC | humidityPct | windKph | density (kg/m³) | planingLift | lateralDrag | clumpSize | plumeHangTime (s) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Champagne cold-smoke | −15 | 60 | 5 | 35–45 | 1.0 | 0.25 | tiny | 4–6 |
| Hokkaido blower | −8 | 75 | 10 | 45–70 | 0.9 | 0.35 | small | 3–4 |
| Settled / wind-packed | −6 | 70 | 35 | 90–140 | 0.6 | 0.6 | small–medium | 1–2 |
| Heavy coastal / wet | −1 | 95 | 10 | 180–300 | 0.3 | 1.0 | large clumps | < 1 |
| Wind slab / breakable crust | any, after wind | — | 40+ | surface layer dense | breaks then sinks | spikes on break | plates/blocks on break | low |

- **Default Hokkaido preset is still open:** the research doc asks whether the default should be authentic ultra-light Furano-type snow (under ~40 kg/m³) or the heavier classic blower. Ask me before locking it; don't pick silently.
- **T4 budget:** the NVIDIA T4 has **16 GB GDDR6** and **8.1 TFLOPS FP32**, so memory is plentiful but compute is modest. Spend the budget on the snow near the skier and keep distant snow cheap.

### Studio pipeline: Snow Gym → Vertical Slice → Full Mountain

Build in this order. A later stage never starts until the earlier stage's gate has passed and I've approved it.

1. **Phase 1: Bare Snow Gym (Whitebox).** One plain ~400 m slope, placeholder grey/white art. **No menus, no tricks, no outfit picker, no HUD, no full mountain, no touring.** Only the four snow subsystems below, the skier on skis, the chase/8mm camera, the Xbox controller, and the F5 debug menu with the snow sliders. Goal: linked S-turns in powder feel effortless and hypnotic, and Champagne vs Heavy Wet feel clearly different.
2. **Phase 2: 60-Second Hokkaido Vertical Slice.** Dress *one* ~60-second run (birch glade, a few booters/pillows, mist, lighting, black and red anime look, the plush Devin otter skier, first tricks, the calm Japanese music and snow soundscape) to final quality. This proves the whole game works together on top of the finished snow.
3. **Phase 3: Full Backcountry Bowl & Polish.** Only after the vertical slice sings: the rest of the mountain and other areas, touring, the full trick catalog, cameras including the GoPro mode, outfits, filming/segment editing, hazards and polish.

The numbered phases further down this prompt ("Phases") still describe *what* gets built; this pipeline decides *when*. Where they conflict, this snow-first order wins: the Phase 1 there (ski feel & the Snow Gym) becomes the Snow Gym, and tricks, booters and outfits move to Phase 2 or later.

### The 4 isolated snow subsystems (one stacked PR each, in Phase 1)

All four are centered on **`SnowField`**, a first-class data layer that weather, ski physics, terrain, shaders, particles and audio all read from every frame. Snow is never a set of separate visual hacks.

- **PR 1: `SnowField` (Data Layer).** A spatial grid / render-target (skier-centred clipmap is fine) storing, per cell: snow **depth**, **density (kg/m³)** derived from `tempC`, `humidityPct`, `windKph` and riming (doc §1.7), **liquid water content %** (kept strictly separate from density), **crust strength** (`crustStrength`, for wind slab / breakable crust), compression, surface type, and the **runtime heightfield deformation**: the sunken trench plus **mass-conserving raised berms** (snow removed from a track moves sideways into berms or into particles/sluff, never just deleted). Tracks persist for the session. Verified with a **debug heatmap** view (toggle density, depth, liquid water, crust, deformation) before any fancy graphics exist.
- **PR 2: `SkiSnowSolver` (Physics).** A **fixed-timestep (60–120 Hz)** contact solver that samples `SnowField` at each ski's **tip, waist and tail** to compute **sink damping**, **hydrodynamic/displacement planing lift** (the **porpoise** bounce), **edge hold**, and **lateral drag**, plus tip dive/bog when slow or backseat, and crust break-then-sink. Old tracks, skin tracks and crust must be *felt*. Verified with **force-vector overlays** and **live sliders** (`snowDepth`, `planingLift`, `sinkDamping`, `lateralDrag`, `turnRebound`, `tipDiveThreshold`, plus the weather inputs `tempC`, `humidityPct`, `windKph`).
- **PR 3: `SnowRenderer` (Visuals).** **Runtime tessellated heightfield displacement** driven by the deformation buffer near the skier (inspired by *God of War Ragnarök*'s move to hardware tessellation and *Horizon: The Frozen Wilds*' persistent deep-snow trails), with real 3D trench walls and berms, **stylised shadow shapes** in trenches (deep black to dark crimson in the black and red anime look, see "Look"), **micro-glint sparkle** (strongest on cold dry snow in sun), darker compressed snow in tracks, and **wet vs dry roughness**. Never 2D decal tracks.
- **PR 4: `SnowFX` + `SnowAudio` (Feedback).** **Two-tier GPU compute particles**: ballistic **snow chunks**/sluff with real mass, and lingering **volumetric cold-smoke plumes** that white-room the lens; plus **surface-reactive audio** (muffled powder silence, crisp chatter on crust, chunky wet snow). Chunk size, plume hang time and sound all read `SnowField` density and liquid water content (see the preset table).

Each of these stacked PRs gets its own visual gate clip. Later systems (tricks, touring, avalanche, cameras) query `SnowField` instead of inventing their own snow.

### Hard "Snow Gate" (must pass before Phase 2)

Before Phase 2 (the vertical slice) begins, attach a **side-by-side Snow Gym gameplay clip of the exact same carve** (same line, same speed range, same camera) in:
- **Champagne Cold-Smoke (`−15 °C`, 60% RH, 35–45 kg/m³)**, and
- **Heavy Coastal/Wet (`−1 °C`, 95% RH, 180–300 kg/m³)**.

The clip must show **visibly distinct**: sink depth, porpoise rebound, trench/berm profile, and plume hang time (4–6 s lingering cold smoke) vs heavy fast-dropping clumps (< 1 s). Also include the `SnowField` debug heatmap for both presets. If the two presets look or feel the same, the gate has not passed. I approve the gate before any Phase 2 work starts.

### *Steep* (2016) benchmark

- **Keep from *Steep*:** massive vertical terrain scale and steep chutes with long sightlines; visceral rider **mass and momentum** (weight shifting into carves, arms/poles reacting in big air) with **dynamic wind and surface audio**; and an **optional first-person GoPro camera mode** alongside the primary handheld 8mm ski-filmer camera.
- **Beat *Steep*:** no hard white plane with 2D decal tracks; no sparse alpha-smoke puffs; no flat grey shadows (use clear, stylised shadow shapes in snow that stay readable against the lit snow); no floating arcade `+140 X3` score HUD. JAPOW wins on real-depth 3D trenches and berms, weather-driven snow, fluid-layer porpoise physics, and dense GPU cold-smoke.

## How we work

1. **Game bible.** Before anything else, create `BIBLE.md`: what this game is, the references, the core loop, art direction, controls, tuning defaults, a "what's fun" list, a decisions log, and "rules from my corrections". Read it at the start of every phase and keep it current.
2. **Fun part first, graphics later.** The fun part is the ski feel in powder, landing real tricks, and the payoff of filming a good line. Get that playable and fun with placeholder art before any lighting or polish work. Always ask: is it fun?
3. **References and studying real ski videos.** Ask me for reference images, YouTube/Vimeo ski-film links (EA Skate, *Steep*, PBP and MSP ski films, Japan powder edits, specific trick clips), and timestamps. Build a small helper script using `yt-dlp` and `ffmpeg` to download any clip I give you and slice each 2–4 second trick or camera shot into a 6–8 fps contact sheet in `references/tricks/` or `references/video/`. Inspect those frames visually to break down the exact takeoff pop, off-axis set, grab window, spot-the-landing phase, and knee absorption (and use open-source pose estimation on clean side-angle clips if helpful). Compare screenshots of the in-game skier side-by-side against the real frames. Teach me the graphics and game-feel terms that describe what the references do so I can be specific with you. If you have a persistent mode, use it and don't stop until the look and motion match the references I approve. Pick a visual style you can actually deliver well on Windows PC with the Xbox GDK on the NVIDIA T4 GPU VM, rather than promising photorealism you can't.
   - **Starter reference videos (pull and slice in Phase 0):**
     - `https://www.youtube.com/watch?v=WuBJhS5vjmY` (*Powder Skiing in Hokkaido - Japan's North Island*, Joe Dickson) — study the snow texture, birch trees, lighting, blower powder spray, turn cadence, and camera framing.
     - `https://www.youtube.com/watch?v=xi9katdH2ZM` (*Abstract: A Freeski Exhibition | (Full Movie) 4K*, Red Bull Snow) — rich source of backcountry skiing, tricks, line choice, and real ski-film camera work; slice key trick, pillow, and camera segments into `references/tricks/` and `references/video/`.
       - My two reference frames (birch-glade face-shot, and the village kicker from *Abstract* at 7:24) are described under "Look" below.
   - **Stylish backcountry, deep powder and big jump references (pull and slice in Phase 0 too; all checked live on 19 Dec 2026):**
     - `https://www.youtube.com/watch?v=hjaqXq4txBE` (*SAMMY CARLSON || KAMASE*, Sammy Carlson) — Sammy linking pillow zones and knife-edge spines in Japan, BC and Alaska; study pillow-to-pillow flow and how landings get absorbed in deep snow.
     - `https://www.youtube.com/watch?v=8bV9xAp-V-4` (*Japan's Deepest Powder: Skiing Through Endless Storms*, Teton Gravity Research) — Maggie Voisin, Teal Harle and Nick McNutt on Japan's deepest storm days; study bottomless blower snow, face shots and how the snow swallows the skier.
     - `https://www.youtube.com/watch?v=Hn21UDVOk3E` (*LO & BEHOLD | Henrik Harlaut*, Monster Energy) — Harlaut's loose, butter-heavy style; study butters, slow spins and tweaked grabs.
     - `https://www.youtube.com/watch?v=75uL12ZJTxc` (*Candide Thovex - A bit of skiing*, Candide Thovex) — home-run laps; study playful, effortless line choice and speed carried through terrain.
     - `https://www.youtube.com/watch?v=WDRGBpLrzEA` (*Keep Your Tips Up | Sean Pettit Full Backcountry Part*, Red Bull) — Pettit's 2016 backcountry part; study big natural features, big air and stomped landings.
     - `https://www.youtube.com/watch?v=rHf2hfGXSIw` (*Tanner Hall - Exclusive Poor Boyz Productions Edit (2009)*, Poor Boyz Productions) — the classic PBP freeski-film look and big, stylish airs.
     - `https://www.youtube.com/watch?v=E3zFEhrcAvU` (*THIS IS HOME - A Film By The Faction Collective*, The Faction Collective) — big-mountain freeride lines and ski-film camera work.
     - `https://www.youtube.com/watch?v=yClSokmYYgk` (*Eye Trip (2010) - Full Ski Movie*, Level 1) — creative freestyle in natural terrain (Wallisch, Casabon, Harlaut and others).
   - **Per-trick clips:** every grab and rotation in `data/tricks-db.json` has `reference_video_url` (with a `?t=` start time where the clip is inside a longer video), `reference_video_title` and `reference_video_note`; the readable list is in `docs/tricks-database.md` under "Reference videos". Use these to slice takeoff, grab window and landing frames for each trick. `null` means no verified clip was found; ask me rather than substituting a guessed clip.
   - Ask me for any extra timestamps or specific trick clips to add.
4. **One build, tuned in one session (no prototype sets).** Credits are limited, so don't build sets of prototypes or switchers. When a feel question isn't settled (ski physics, trick rotation/grab controls, camera, powder spray, film scoring), build one version, expose its tuning values in the F5 debug menu, and iterate with me on my feedback, one change at a time. If I ask to compare options, show me the same moment with different slider values or before/after clips, and tell me the trade-offs.
5. **F5 debug menu.** Build an in-game debug panel on F5 with live sliders for the tuning values: gravity, edge grip, powder drag, float, turn speed, pop force, spin/cork rotational inertia, tuck speed multiplier, spray amount, touring speed and turbo multiplier, camera distance and lag, snow depth, wind, time of day, and so on. Changes apply live. Add "copy values" and "reset" buttons so I can paste my chosen values back to you as the new defaults. It must not ship in the player build.
6. **Save every correction.** When I correct you, fix it, and save the correction as a one-sentence rule in the right place (`BIBLE.md` rules, or a house-rules doc for that area), so I never have to repeat it.
7. **Show, don't just tell.** I'll send screen recordings of myself playing and pointing at what I like and don't like. Turn them into a keep list and a fix list, in my words, and confirm before changing anything.
8. **One Devin session.** Credits are limited, so all work happens in this one Devin session, one stacked PR at a time. Don't start parallel child sessions or other agents.
9. **Verify by running it.** Never tell me "it works". Build and launch the game on the Windows T4 GPU VM, play it with controller input, take screenshots and clips from the desktop, and show me the evidence. If something is broken, say what and why.
10. **Every bug becomes a test.** Turn each bug you fix into a permanent automated test (a property test where it fits) so it can't come back.
11. **Keep a decision log.** For long runs, keep `decisions.tsv`: time, phase, decision, why, evidence (screenshot, clip, commit or test), result.
12. **Keep the code lean.** Clear module boundaries (`terrain/`, `physics/`, `tricks/`, `touring/`, `snow/`, `avalanche/`, `camera/`, `film/`, `render/`, `audio/`, `ui/`), deterministic fixed-timestep physics separate from rendering, and delete dead code once decided.

Stop and show me at the end of each phase below. Don't move on until I've played it or seen the evidence.


## Devin setup: skills, plan first, stacked PRs in one session, playing the build, recordings

This follows the devinworkshop.dev lab "Build a browser game and play-test it", run in one Devin session with stacked PRs.

1. **Repo skills.** Keep repo skills in `.agents/skills/`: `design/SKILL.md` (the black and red anime look and the plush Devin otter skier in "Look" below) and `play-test-game/SKILL.md` (how to run the game, play it with controller input, a debug state hook (game state readable for testing), a `?speed=0.25` slow mode for play-testing, and what recordings must show). Follow them throughout the session.
2. **Plan first.** At the start of each phase, write or update `docs/plan.md`, post the plan, and wait for me to reply "Approved" before building that phase.
3. **Stacked PRs (no giant phase PRs).** Break every phase into small, single-purpose stacked PRs (`phase-1/01-terrain` -> `main`, `phase-1/02-physics` -> `phase-1/01-terrain`, `phase-1/03-controls` -> `phase-1/02-physics`, etc.). Keep each PR focused on one system or milestone, self-contained, and passing tests + Windows/GDK build. In every PR description, state its stack position (e.g., `Stack 2/4 — base: phase-1/01-terrain`), link the parent/child PRs, and attach gameplay clips or screenshots for anything visual. When an earlier PR in the stack merges or changes, rebase the downstream branches cleanly.
4. **One session builds the stack, one PR at a time.** Build each stacked PR in this session, in stack order, with automated tests (using the test framework that fits the engine chosen in Phase 0). After each stacked PR, stop and wait for my feedback or approval before starting the next one. Don't start parallel child sessions.
5. **Let me play it.** When something is playable, launch the build on the Windows VM and tell me it is ready in the Computer viewer, so I can play it with my Xbox controller (or keyboard fallback) inside the session. Keep sending updated builds while we iterate on my feedback.
6. **Play-test and record.** Before saying a PR or phase is ready, play-test the running build with controller input, following `play-test-game` and the Xbox plugin's `build-and-test` skill. Do not change the game state from code. Record real gameplay showing what the PR/phase requires.
7. **PR checklist.** Every stacked PR includes: its stack order and base branch, test and bot results, gameplay recording/screenshots (including design-skill states next to reference frames when visuals change).
8. **PR template.** Fill out `.github/pull_request_template.md` on every stacked PR: stack position and base branch, target and reference, modeling and assets, playtest (controller and bots), and iteration with before/after clips.

## Platform: Windows PC and Xbox, on Devin's Windows T4 GPU VM

- **Machine:** Run sessions on a **Windows** machine with the **NVIDIA T4** GPU turned on (machine picker → Windows → NVIDIA T4). Attaching a GPU doesn't install the driver, so install the NVIDIA driver if needed and run `nvidia-smi` to confirm the T4 is there before GPU work.
- **Xbox tooling:** Use the **XBOX Development** plugin (Customize → Plugins) and its skills: `setup` (Xbox CLI, Visual Studio and the GDK), `build-and-test` (build, launch, test controller input), `troubleshoot` (controller, GPU and capture problems on VMs), and `demo-clips` (trailers and clips). Target **Windows PC with the public GDK** first. Console builds need Microsoft's GDKX through ID@Xbox, so don't claim console testing.
- **Engine:** In Phase 0, compare Unity, Unreal, Godot and native DirectX, and recommend the engine that builds and runs most cleanly with the Xbox GDK on the Windows T4 VM and can deliver the black and red anime look at a steady 60 FPS. Explain the choice and wait for my approval.
- **GPU proof:** Make sure the game renders on the T4, not a software adapter (Microsoft Basic Render Driver / WARP). Log the adapter the game uses, and report measured frame time and FPS from live gameplay, not from an exported video.
- **Playing it yourself:** I can watch and play on the session's **Computer** viewer. It can forward a connected Xbox controller to the session (Game controllers menu). Devin should test controller input itself, and say clearly whether a real controller or a virtual/keyboard fallback was used.
- **Cross-platform friendly:** I also test locally on my **16 GB Apple Silicon MacBook**, as well as on your **Windows NVIDIA T4 VM**. Where it is compatible with the Windows PC / Xbox GDK target, keep the core graphics and engine architecture cleanly cross-platform (for example Metal / Vulkan / DX12 through **Godot 4**, or **wgpu** / **SDL3**), and keep working memory under about **4–6 GB** so a build can run on my Mac. Include this in the Phase 0 engine comparison. The Windows PC / GDK target stays the primary target.
- **Captures:** Record gameplay from the Windows desktop and attach the recordings to the pull request. Use the plugin's `demo-clips` skill for trailer-style cuts, labelled with the real platform ("Windows PC with Xbox controller").

## Controls: Xbox controller, EA Skate style

Design for an Xbox controller first, with dual analog sticks and triggers, the way EA Skate uses the sticks for tricks. Starting scheme (tune it with the F5 debug sliders and my feedback):

- **Left stick:** carving, weight shift and edge angle while skiing; walking and steering in touring mode.
- **Right stick:** wind-up and pop, cork / off-axis set and spin direction, tweak and shifty in the air, nose/tail butters on the ground.
- **LT / RT:** grabs and edge pressure (for example LT and RT plus stick directions for different grabs like Japan, mute, safety, tail).
- **Buttons:** skin on/off and transition, turbo while held in touring mode, tuck, camera switch, restart.
- Keyboard and mouse as a fallback only.

## The vision

**Feel: EA Skate, for skis.** Expressive, analog, momentum-based. The skier has weight. Speed is earned from the slope and spent on turns. Style comes from how you link turns, slash, pop, set an axis, tweak a grab, and stomp a landing, not from arcade button-mashing combos. It should reward practice and punish sloppy input without feeling punishing.

**Setting: Japan powder.** Deep, dry, cold blower snow. Mountains are generated from the character of famous Japanese backcountry areas, and the player picks one:
- Niseko / Mt. Yotei: open bowls and birch glades
- Asahidake: volcanic terrain, steam vents, wide alpine bowls
- Rishiri Island: a steep volcanic cone rising from the sea, couloirs
- Tokachidake / Furano: pillow lines, snow-covered lava, tree runs
- Hakuba and the Northern Alps: big vertical, steep spines, cornices

Each area gets its own terrain features, tree type and density, snow character, and weather tendencies. Use the places as inspiration for generated terrain, not copied real-world map data.

**Core loop: make a ski film.**
1. Pick a mountain and a weather day.
2. Scout and access: look at the face, read slope angle and snow, plan a line, and either drop from an access point or strap on skins in touring mode to walk up to an untouched ridge, pillow stack, or couloir.
3. Transition to ski mode, drop in, and ski the line.
4. Film it with ski-film camera setups: follow cam from a riding partner, valley telephoto long lens, helicopter or drone cam, GoPro POV, and a replay/filmer mode where you place and move the camera after the run.
5. Review takes, pick the best shots, and assemble a segment with cuts, slow motion, and a title card.
6. The segment gets scored on line choice, style, flow, trick execution and grabs, powder shots, air and landings, and camera work. Then go again, or try a bigger line.

**Tone.** Raw, real ski-film grit. Handheld-feeling cameras, natural sound, crew energy. Not a polished resort game.

## Extreme reality

- **Touring mode with turbo:** Let the player strap on climbing skins, unlock heels, and skin up ridges or bootpack steep couloirs on foot to reach lines, scout drop-ins, or hike back up to hit a pillow/booter again — leaving a real skin track in the snow. Include a **turbo / time-lapse toggle** (fast-forward speed-up with a subtle ski-film time-lapse feel) so touring never turns into a slow slog.
- **Backcountry freestyle tricks:** Full trick set driven by physics, wind-up/pop timing, and axis control rather than canned animations:
  - Spins and off-axis rotations: flat spins (180 through 1080+), corks, **double corks**, rodeos, mistys, bio flips, backflips, and frontflips, with realistic tuck-to-spin-faster / open-up-to-spot-the-landing rotational inertia.
  - Switch skiing: ski, pop, and land switch.
  - Real ski grabs and tweaks: Japan, mute, safety, tail, nose, blunt, octo, plus shiftys and tweaked grabs that hold style and stabilize the air.
  - Backcountry features: nose/tail butters off rollers and pillows, wind-lip pops, cliff drops, and natural hits.
- **Powder:** depth and float. Skis sink and rise with speed. Deep blower face-shots that cover the camera. Persistent tracks carved into the snow that stay for the session.
- **Turns:** carving, slarving/slashing, and hop turns in tight steep terrain, each with different spray, speed loss, and sound.
- **Air and landings:** drops and cliffs track airtime, rotation, axis alignment, and landing angle. Stomping a landing on a steep transition absorbs impact and keeps speed. Landing flat, backseat, under-rotated, or too fast means a slam or tomahawk.
- **Sluff and avalanches:** slope angle per patch of terrain, with the 30° to 45° range as the prime avalanche zone, wind-loaded slopes, and convex rollovers. Sluff runs with the skier on steep faces. Triggering a slab means a visible fracture and a slide down the fall line. Terrain traps punish being caught, and escaping sideways is possible. Include a slope-angle shading overlay for scouting.
- **Japanese winter weather:** storm days with heavy snowfall and low visibility, flat light where rollovers disappear, bluebird days, and alpenglow.
- **Sound:** wind tied to speed, muffled powder turns, ski chatter on wind crust, skinning glide and pole plants in touring mode, the quiet after a face-shot, and the roar of a slide.


## Deep powder, jumps and style (the core feel)

These three are the heart of JAPOW. If the powder feels shallow, the jumps feel small, or the tricks look robotic, it isn't done, however good the graphics are.

**Bottomless, waist-to-chest-deep blower powder**
- Powder days put waist-to-chest-deep blower snow on the good faces. The skis ride under the surface; you see the trench and the spray, not the skis.
- **White-room face shots:** in deep, fast turns the blower spray comes up over the skier's head and covers the camera for a moment, then clears. Use the chest-deep birch-glade face-shot frame under "Look" as the target.
- **Deep carved trenches:** turns cut deep S-shaped trenches that stay in the snow for the session, with clean walls and snow piled on the outside of each turn.
- **Float vs bog:** with speed and forward pressure the skis plane up and float on the powder. Leaning back, getting slow, or landing backseat makes the tips dive and the skier bog down, lose speed and get stuck. Powder rewards momentum and punishes sitting back.
- **Plumes:** pillow lines, drops and landings throw explosive powder plumes that hang in the air, drift downwind and settle slowly. Landings in deep snow are soft and quiet, with a big cloud instead of a hard slap.

**Big backcountry jumps, booters, natural kickers and pillow drops**
- Features: hand-built backcountry booters, wind lips, cornices, cat-track gaps, cliff and pillow drops, and rollers. Spread them through every mountain area, from small rollers to big booters.
- Give big features enough air time that the trick and the grab actually read: time to set the axis, reach and hold a grab at the apex, tweak it, let go and spot the landing. Small hits are for shiftys, butters and small spins.
- Landings are steep, deep powder transitions, so a well-timed stomp keeps speed and throws a plume; a flat or backseat landing in deep snow bogs down or slams.

**Pure freeski style**
- Tweaked grabs held cleanly at the apex, not tapped and released. Holding a tweaked grab longer scores more style.
- Slow, controlled, stylish spins (steeze) beat fast robotic button-mashing. Spinning faster than needed or mashing inputs should not score better than a smooth, held trick.
- Effortless nose butters (and tail butters) off rollers and pillows, shiftys, and loose, surfy powder turns.
- Clean stomps into bottomless landings, riding away with speed and a plume behind.
- Scoring in `data/tricks-db.json` and the Phase 4 segment score should reward grab hold time, tweak, smooth rotation and stomp quality, powder shots and air, not trick spam.

Use the stylish reference clips listed under "References and studying real ski videos" above, and the per-trick clips in `data/tricks-db.json`, to judge powder, jumps and style.

## Look: bold black and red Japanese anime style

**Art direction update (20 Dec 2026):** JAPOW is still a **serious backcountry skiing game**: EA Skate-style skiing, the big-mountain scope of *Steep*, a real ski-film feel, Japanese powder. It is not a cartoon joke game. The look changes from the earlier pale blue-white 16mm film direction to a **bold black and red Japanese anime style**: high contrast, sharp ink outlines, deep black shadows, crimson/red accents and lighting, and dramatic anime shading. Full bible: [`docs/art-direction.md`](docs/art-direction.md).

**References** (the image files are not committed to this repo; ask me for them if you need them):
- **Approved key art:** JAPOW written across a sideways hot dog at the top, DEVIN at the bottom, the plush Devin otter with ski goggles sitting in front of Mount Fuji and a red rising sun, framed by snowy birch trees. Use it for the character's identity and the title/poster look.
- **Black and red anime gameplay concept:** the plush Devin otter skiing on two separate skis with ski poles through a snowy forest, Mount Fuji behind, deep black shadows, crimson lighting and sharp ink outlines. Use it for the in-game look.
- **Style reference:** [this dark, high-contrast anime video](https://x.com/tetsuoai/status/2134417211997737068): sharp ink linework and dramatic shading. Take the linework, contrast and drama, not its setting.

The anime look can be done on the dedicated NVIDIA T4 GPU (16 GB) with real rendering: cel/toon shading, ink outlines, volumetric snow fog, GPU snow particles, persistent snow deformation tracks, and a black and red post-processing grade.

- **Anime rendering:** sharp ink outlines on the skier, trees, rocks and terrain edges; cel shading with hard-edged shadow shapes; deep black shadows; crimson/red rim light and accents; dramatic contrast.
- **Color:** black, deep charcoal and crimson red for shadows, sky, trees in shadow, accents and the grade. **Snow stays readable:** snow can stay white or light where needed so trenches, berms, tracks and powder spray are always visible. The black and red styling lives in the shadows, sky, accents and post-processing. Snow must never disappear into red.
- **Snow is still the #1 priority.** The anime style is how the snow looks; it never replaces real 3D trenches, berms, chunks and plumes with flat drawn shapes.
- **Villages:** small Japanese mountain villages in the valley below the backcountry bowls and hits are a signature visual: wooden houses, utility poles, cedar forest, overcast valley, drawn in the same ink-and-shade anime style.
- **Title card and segment transitions:** the title screen uses the approved key art look (JAPOW across the sideways hot dog, DEVIN at the bottom, plush Devin otter, Mount Fuji, red rising sun). Segment cuts can use a red rising sun motif. Ask me before changing the title design.
- **Earlier reference frames** (save them in `references/frames/`; if they aren't attached or committed, ask me for them). Use them for snow depth, spray, trees, the village and camera framing, not for the palette or the character:
  - Whiteout Hokkaido birch glade, chest-deep powder face-shot: a skier buried in blower spray, pale birch trees fading into mist.
  - Backcountry snow lip / kicker launching over a snow-covered Japanese mountain village (wooden houses, utility poles, cedar forest, overcast valley), from Red Bull's *Abstract* at 7:24, with a crossed-ski grab.
- Put this look in `.agents/skills/design/SKILL.md` so the session follows it. Add F5 sliders for outline thickness, cel-shadow strength, red tint strength and vignette.

**The skier: Devin as a plush otter.** The main character is **Devin, as a plush otter**, matching the approved key art: a stuffed plush otter with tan-brown fur, a cream-white muzzle and chest, a black nose, whiskers, small dark eyes and ski goggles. It **skis on two separate skis and holds ski poles. Never a snowboard.** It is drawn in the same black and red anime style, but it stays recognisably the plush otter. Its movement is serious, weighted skiing (see "Fall-line rhythm" below), not slapstick.

**Optional outfit picker (with cloth physics).** Optional clothing can go on the plush otter if it still reads clearly as the otter. Add a kit picker (in the menu, and before dropping in) so I can choose. Every kit uses real wind/spring **cloth physics**, so jackets, hoods and baggy pants ripple and snap during high-speed powder turns and big airs.

1. **Hokkaido backcountry baggy:** burnt-orange oversized gore-tex shell jacket and baggy dark snow pants, goggles, helmet or beanie.
2. **Old-school 80s/90s hot-dogger:** a vintage color-blocked neon/teal/magenta/yellow one-piece snowsuit or retro racing shell, a headband or pom beanie, retro wraparound or glacier shades, and loud retro ski graphics.
3. **Additional swappable shells and kits:** for example a muted olive or navy Japanese backcountry shell, each with the same cloth physics.

The default look is the plush otter as in the approved key art. Ask me before making any outfit the default. Put the outfit list and colors in `BIBLE.md`, and let me add or change kits.

**Graphics upgrades: beat sterile arcade park ski games.** Digital park ski games with flat white snow, an empty blue gradient sky, tiny flat snow puffs, a rigid skier, a locked camera and neon HUD boxes are the baseline to beat. On the NVIDIA T4, aim for these five:

1. **Volumetric deep powder, readable in the anime style:** deep, persistent heightfield trenching (waist-deep S-turns), stylised cel-shaded shadow shapes in snow crevices that stay clearly separate from the lit snow, micro-glint crystal sparkle, and thick, lit volumetric powder plumes that wash across the lens on face shots.
2. **Volumetric Hokkaido atmosphere in black and red:** layered height fog and mist tinted dark and crimson, ink-outlined birch trees fading into haze, drifting wind-blown snowfall with depth parallax, and dramatic red light shafts. Never a flat blue gradient sky.
3. **Real ski-filmer camera and anime post stack:** follow-lag, subtle handheld filmer shake, speed-driven FOV breathing, shallow depth of field so distant villages and peaks are softly blurred, ink outlines, cel shading, deep blacks and a crimson grade that keeps snow readable.
4. **Cloth, fur and weighted IK style:** dynamic wind flutter on any outfit, plush fur that reacts to speed and spray, smooth IK hand-to-ski grab blending, loose pole posture and weight shifts. Never rigid snap-to-pose canned animations.
5. **Near-HUDless film UI:** no cluttered neon arcade HUD boxes or giant pop-up trick banners during gameplay. A minimal readout, or zero HUD in filmer mode, so every frame looks like an anime ski-movie still.

## Trick database

Use the structured rotations and grabs database at `data/tricks-db.json` (readable version: `docs/tricks-database.md`). The trick detector, scoring, and IK grab targets must use its real freeskiing anatomy and physics instead of guessing. Each grab and rotation also carries a verified YouTube reference clip (`reference_video_url`) where one was found. If it's missing, ask me for it before building tricks, and don't invent definitions that contradict it.

Reference photos of grabs and rotations are in `references/tricks/grabs/` and `references/tricks/rotations/`, with a contact sheet of the grab photos at `references/tricks/grabs-contact-sheet.jpg`. Each trick's photo path is in its `reference_image` field.

## Words to use (so we're specific)

- **Game feel & tricks:** momentum preservation, weight transfer, input buffering, coyote time (for pops off lips), angular momentum and inertia tensor (tuck vs open), anticipation and follow-through, full-body IK and procedural grab targets, ragdoll blending on slams, camera lag and look-ahead, diegetic UI, silhouette readability.
- **Look:** physical sun and sky, aerial perspective, volumetric fog and blowing snow, subsurface scattering in snow, snow accumulation, GPU particles and soft particles for spray, PBR materials, ACES or AgX tone mapping, color grading, film grain, depth of field for telephoto shots, TAA.
- **World:** procedural terrain, instancing for trees, LOD, terrain blending.
- **Performance:** frame budget, GPU profiling.

## Phases

**Order override:** follow the snow-first studio pipeline at the top of this prompt (Phase 1 Bare Snow Gym → Snow Gate → Phase 2 60-second vertical slice → Phase 3 full backcountry bowl & polish). Snow comes first; menus, tricks, outfits and the full mountain wait until the Snow Gate passes.

- **Phase 0: Setup.** Confirm the Windows T4 GPU VM and driver (`nvidia-smi`), set up the Xbox CLI, Visual Studio and the public GDK with the XBOX Development plugin, recommend the engine, then create the project, the repo skills in `.agents/skills/` (design with the black and red anime look and the plush Devin otter skier, and play-test-game), `data/tricks-db.json`, `references/frames/`, `BIBLE.md`, the decision log, the `yt-dlp` + `ffmpeg` video-to-contact-sheet script in `scripts/`, and a list of the reference images and ski-film clips you want from me. The visual style is the black and red anime style in "Look" above and `docs/art-direction.md`; propose how to deliver it well on the T4.
- **Phase 1: Ski feel & the Snow Gym.** The bare Snow Gym: one plain ~400 m slope, placeholder art. In the same session, build one ski-feel and control version (powder turns, pop, cork/double-cork axis control, and grabs, using `data/tricks-db.json`) and tune it with me through the F5 debug menu; no sets of prototypes. Launch the build so I can play it with my Xbox controller in the Computer viewer. Add the F5 debug menu (on keyboard, also reachable from a controller shortcut). Deliverable: clips of the Snow Gym stacked PRs, frame-by-frame comparison against any reference trick clips I give you, and the Snow Gate evidence.
- **Phase 2: Powder, terrain, and touring mode.** Powder depth and float, persistent ski and skin tracks, face-shots, touring mode (climbing skins, bootpacking, transition, turbo fast-forward), one generated Japan-style mountain with birch trees, pillows and a small Japanese mountain village in the valley below, and a first black and red anime look pass (ink outlines, cel shading, deep blacks, crimson accents, plush Devin otter skier) with the snow still readable. Keep building in the same one session, one stacked PR at a time; no parallel child sessions. Headless bots ski and tour random lines to find places where the skier clips through terrain, gets stuck, falls through the snow, or crashes. Save each failure as a replay seed and fix until they pass.
- **Phase 3: Mountains and scouting.** The five mountain areas, the mountain picker, the scouting view with slope-angle overlay, weather days.
- **Phase 4: Filming and the segment.** Camera setups, replay/filmer mode, take review, segment editor, scoring from `data/tricks-db.json` (including trick variety, clean grabs, and stomp quality), and the sunrise film-burn transitions and rising sun title card.
- **Phase 5: Hazards.** Sluff, slab releases, terrain traps, bad landings.
- **Phase 6: AAA look and sound pass.** The full black and red anime look (sharp ink outlines, cel shading, deep black shadows, crimson accents and lighting, readable snow, the plush Devin otter on two skis, villages in the valley), lighting, atmosphere, snow rendering, spray, audio, color grading, matched against the approved references and reference frames. Profile performance and hold a steady 60 FPS on the Windows NVIDIA T4 GPU VM (and on a target Windows PC), then remove anything that doesn't earn its cost.
- **Phase 7: Polish and playtest.** Let bots and players try degenerate strategies (for example farming easy flat runs or spamming one trick for score) and fix scoring that rewards boring play. Final pass on feel with the debug menu.

## Report at the end of each phase

- What you built, in plain words
- Evidence: screenshots, clips, test results, frame rate
- What isn't working yet
- What you need from me (references, ski clips to slice, a feel decision)
- Updated `BIBLE.md` and decision log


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


## Audio & Calm Japanese Music (serene soundscape)

- **Music direction:** sparse, meditative **Japanese ambient** in the ***Kankyō Ongaku* / Hiroshi Yoshimura** aesthetic: soft procedural or synthesized **koto**, **shakuhachi** breath accents, warm analog pads, gentle **pentatonic** motifs, lots of space. **No copyrighted tracks**, and no hype EDM, rock, or race music. Generate or synthesize original music (or use clearly licensed/CC0 material and list it), and ask me before using any external track.
- **Dynamic mix:** during deep turns, face-shots and white-rooms, the music **gently ducks** into muffled snow silence, birch-tree wind, and ski-edge/powder acoustics driven by `SnowField` density (cold dry = muffled hush; settled/crust = crisp chatter; wet = heavy chunky slides). It **swells softly** back on ridge traverses, quiet pauses, skinning up, and the 2-second drop-in beat at the top.
- **Surface-reactive snow audio** comes from `SnowFX` + `SnowAudio` (PR 4) and always follows the same `SnowField` data as the visuals.
- Add F5 sliders for music volume, ducking amount and swell speed. Music is part of the Phase 2 vertical slice, not the Phase 1 Snow Gym (the Snow Gym can ship with snow/wind audio only).
