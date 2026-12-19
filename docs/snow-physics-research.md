# JAPOW Snow Physics Research: Real Snow Science, *Steep* (2016), and How a 2026 T4 Build Beats It

*Compiled 19 Dec 2026 for Jory's JAPOW build (Devin, Windows VM, NVIDIA T4). Every factual claim below links to a source that was opened and checked while writing this doc. Anything that is a design choice rather than a measured fact is labelled **[design]**. Anything inferred from sources rather than stated by them is labelled **[inference]**.*

---

## 0. TL;DR

1. **Snow type is set mostly by temperature, then by crystal shape, wind and riming.** Colder and drier gives lighter, less cohesive snow; warmer gives wetter, stickier, denser snow. Dendrites (the branched "star" crystals that grow fastest near −15 °C in the cloud) pile up with the most air between them.
2. **Real Hokkaido snow is lighter than the brief assumed.** Furano's December–March normal snow-liquid ratio is about **26:1**, which is **under 40 kg/m³**. That is lighter than "champagne 50–80 kg/m³".
3. **Two different "%" numbers get mixed up.** "Water %" as *snow density ÷ water density* (50 kg/m³ ≈ 5%) is **not** the same as *liquid water content* (how wet the snow is). Dry powder has essentially **0% liquid water**. Snow only turns "moist/wet" as it approaches or passes 0 °C.
4. ***Steep*** ran on **AnvilNext 2.0** (the *Ghost Recon Wildlands* engine) and had **dynamic terrain deformation**: ruts in the powder detailed enough to show each ski and each pole separately (IGN review, 2016). No public Ubisoft Annecy engineering talk that explains *how* Steep's snow deformation, shading or particles were built was found, so this doc does not claim internal details.
5. **Best-in-class snow deformation is now done with GPU-written height/deformation maps plus tessellated displacement** (God of War Ragnarök moved from screen-space parallax to hardware tessellation; Horizon Frozen Wilds added persistent deep-snow trails in 2017). JAPOW's edge is not one trick but the combination: **weather-driven snow properties + physical trenching with berms + mass-conserving displacement + GPU powder particles + snow that feeds back into ski physics.**

---

## 1. Real snow science → game physics

### 1.1 Temperature and humidity decide crystal shape

- The **snow crystal morphology diagram** (Nakaya diagram) shows that crystal shape changes strongly with temperature: thin plates near −2 °C, slender columns near −6 °C, large thin plates near −15 °C. It also shows that **low humidity gives simpler crystals, and high humidity gives faster growth and more complex, branched forms** such as fernlike stellar dendrites. Source: Kenneth Libbrecht, *Guide to Snowflakes*, SnowCrystals.com — https://snowcrystals.com/morphology/morphology.html
- So humidity matters for *how the crystal grows in the cloud*, not directly for how wet the snow on the ground is. Wetness on the ground is governed by temperature near and above 0 °C (see 1.3).

### 1.2 Density, snow-liquid ratio (SLR) and Snow Water Equivalent (SWE)

- **SLR** = depth of snowfall ÷ water contained in it. A ratio of 10:1 means 10 cm of snow melts to 1 cm of water. **Density (kg/m³) ≈ 1000 ÷ SLR**, so 10:1 ≈ 100 kg/m³ and 26:1 ≈ 38 kg/m³. Source: SnowWind Journal, *The Science of Powder (Part 2): Snow-liquid ratio* — https://www.ykhokkaido.com/en/blog/powder-science-02-slr/
- **SWE** is the water equivalent of the snow. Density × depth gives SWE. Avalanche centres estimate new-snow SWE from density. Source: Wright, Comey, McCollister & Rheam (2016), *Estimation of New Snow Density Using 42 Seasons of Meteorological Data from Jackson Hole Mountain Resort*, ISSW 2016 — https://arc.lib.montana.edu/snow-science/objects/ISSW16_P4.05.pdf
- **Temperature vs SLR (JMA rough table, as quoted by SnowWind):**

| Surface temperature | SLR (cm/mm) | Approx. density (kg/m³) = 1000 ÷ (SLR × 10) |
| --- | --- | --- |
| above 0 °C | ~1.1 | ~91 |
| 0 °C and below | ~1.2 | ~83 |
| below −1 °C | ~1.5 | ~67 |
| −3 °C and below | ~1.8 | ~56 |
| −6 °C and below | ~2.0 | ~50 |

  The same source says the ratio changes fastest between +2 and −2 °C, and that **the highest ratios come when the snow-producing cloud layer is around −12 to −18 °C (dendrites, fastest near −15 °C), the wind is light, and there is little riming**. A cloud layer at −5 to −10 °C grows needles and columns, which usually give lower ratios. **Riming** (supercooled droplets freezing onto crystals) and **wind** (which snaps branches and packs snow) both make snow denser.
- **Hokkaido:** Furano's December–March normal is **2.65 cm/mm (≈26:1), under 40 kg/m³**, the highest among Hokkaido's major ski areas. Furano's *bonchi powder* project calls 2.0 cm/mm and above "dry snow" and 1.0 and below "wet snow". (Same SnowWind source.)
- **Hokkaido mechanism:** cold, dry Siberian air crosses the Sea of Japan, picks up moisture and drops it as snow on Hokkaido; winter temperatures stay below freezing so the snow does not turn wet. Source: PowderWeGo, *Hokkaido's Powder: the Driest Snow in Japan* — https://www.powderwego.com/en/post/why-is-hokkaido-s-snow-the-best-in-the-world
- **Measured density depends on crystal type.** Kajikawa, Goto, Kanaya & Kikuchi (2004), *Multiple regression equations for the estimation of new snow density from meteorological elements*, J. Japanese Society of Snow and Ice 66(5), measured dry new snow in inland Akita, northern Japan, and fitted separate equations per crystal type (spatial dendrites, stellar crystals, rimed stellar, rimed spatial dendrites). Density rises with precipitation intensity and with wind speed at 1 m above the snow. Example: spatial dendrites ρ = 13.3 + 53.9·R + 6.54·V₁, with R in mm/h and V₁ in m/s. — https://www.jstage.jst.go.jp/article/seppyo1941/66/5/66_5_561/_article/-char/en
- **Temperature and wind both correlate with new snow density**, but temperature is the stronger predictor; individual days vary widely around the average. (Wright et al. 2016, above.)
- **Fresh fallen snow has low density, under 100 kg/m³**; wind compacts it over time. Source: Mössner et al. (2013), *Measurement of mechanical properties of snow for simulation of skiing*, Journal of Glaciology 59(218) — https://www.cambridge.org/core/journals/journal-of-glaciology/article/abs/measurement-of-mechanical-properties-of-snow-for-simulation-of-skiing/  (PDF: https://www.cambridge.org/core/services/aop-cambridge-core/content/view/00DD7880EF30BFB651D61146B3EFC3FA/S0022143000203870a.pdf)
- **Why warm snow clumps:** near and above 0 °C, crystal surfaces are wet and stick together into large, heavy flakes, and the settled snow is dense and heavy. Below about −10 °C the crystals' surfaces are dry, they don't stick, and they fall as small separate crystals, building soft, light snow. Source: Skiing Hokkaido, *Variation in Snowflake Size: The influence of temperature and moisture content* — https://www.skiing-hokkaido.com/article/goodsnow_hokkaido/ (a ski-tour operator's explainer, not a peer-reviewed source).

### 1.3 Liquid water content: dry → slush

Source: Avalanche.org encyclopedia, *Water content* — https://avalanche.org/avalanche-encyclopedia/snowpack/snow-metamorphism/melt/water-content/

| Class | Liquid water content | Feel |
| --- | --- | --- |
| Dry | none; snow at or below freezing | loose grains won't clump or form a snowball easily |
| Moist | < 3% | clumps easily into snowballs |
| Wet | 3–8% | forms snowballs; air still moves freely between grains |
| Very wet | 8–15% | water can be squeezed out |
| Slush | > 15% | flooded with water |

**Important correction to the brief:** the brief's "4–7% water / 50–80 kg/m³" and "15–25% water / 180–300 kg/m³" only make sense if "%" means *density as a share of water's density* (50 kg/m³ = 5%). As *liquid water content*, 15–25% would be slush, and cold powder is dry (0% liquid water). The table in section 1.6 keeps the two separate.

### 1.4 Wind slab and crust

- **Wind slab:** "Release of a cohesive layer of snow (a slab) formed by the wind drifted snow." Wind moves snow from upwind sides and deposits thicker drifts on the downwind side, e.g. below the lee side of ridges or in cross-loaded gullies. Slabs range from soft to hard and are often smooth and rounded, sometimes sounding hollow. A slab over a persistent weak layer (surface hoar, depth hoar, near-surface facets) can become a persistent slab. Source: Avalanche.org encyclopedia, *Wind Slab* — https://avalanche.org/avalanche-encyclopedia/avalanche/avalanche-problems/wind-slab/
- **Breakable crust [design interpretation]:** a thin cohesive surface layer (wind-packed or melt-freeze) over softer snow. For the game, treat it as a layer with high surface hardness that holds the ski until a load threshold, then breaks and drops the ski into the soft snow below. No specific measured threshold was found in this research, so the break threshold should be a tuning slider.

### 1.5 How powder skiing "porpoise" / planing works

- **Lift:** Wu et al. (2006), *Lift mechanics of downhill skiing and snowboarding*, model the lift on a ski as coming from **transiently trapped air** plus the **compressed solid phase (snow crystals)**. On fine-grained wind-packed snow at 20 m/s, trapped air gave about 50% of total lift for snowboarding and 40% for skiing; **for highly permeable fresh powder the lift contribution from pore air pressure drops substantially.** — https://pubmed.ncbi.nlm.nih.gov/16775556/
  - **[inference]** In deep powder the ski is therefore supported mostly by compressing and displacing snow, not by riding on trapped air. Speed pushes the ski up (planing), and low speed lets it sink. This is the physical basis for a speed-dependent sink depth and a "tip dive" at low speed.
- **Snow reaction force:** Mössner et al. (2013) split the ski–snow force into a **penetration force normal to the surface, a shear force, and friction**. On groomed snow they found the penetration force proportional to the **volume of snow displaced** by the ski, and the failure shear force proportional to penetration depth × tool length. Snow hardness H_V varied from 0.04 to 90 N/mm³ across the snow types tested. (Source above.)
  - **[inference]** This supports making resistance grow with how much snow the ski displaces, i.e. with sink depth, ski area and snow hardness/density.
- **Porpoise rhythm [design, from PROMPT.md]:** pointing down the fall line builds speed → speed and planing lift the ski; arcing across the fall line loads the ski, which sinks and scrubs speed in a cushioned splash; unweighting at the end of the turn lets the ski rebound up and float into the next turn. The six Phase 1 sliders in PROMPT.md (\`snowDepth\`, \`planingLift\`, \`sinkDamping\`, \`lateralDrag\`, \`turnRebound\`, \`tipDiveThreshold\`) map onto this.

### 1.6 Snow types: the brief vs. what the sources support

| Snow type (brief) | Brief's numbers | What sources support | Suggested game reading |
| --- | --- | --- | --- |
| Champagne / cold-smoke powder | −12 to −18 °C, ~4–7% water, 50–80 kg/m³ | Dendrites grow fastest near −15 °C in the **cloud**; highest SLR when cloud layer is −12 to −18 °C, wind light, little riming. JMA ~50 kg/m³ at −6 °C and below at the surface. Furano winter normal under 40 kg/m³. Dry = 0% liquid water. | Lightest end: 35–55 kg/m³ **[design]**, dry, very low cohesion |
| Hokkaido sea-effect blower fluff | −5 to −10 °C, ~7–10% water, 80–120 kg/m³ | Hokkaido's reputation comes from cold Siberian air + Sea of Japan moisture; Furano normal under 40 kg/m³. Needles/columns from −5 to −10 °C cloud layers usually give *lower* ratios than dendrites. | Typical Hokkaido storm day: 40–80 kg/m³ **[design]** |
| Heavy coastal fluff / "Cascade concrete" | −2 to +1 °C, ~15–25% water, 180–300+ kg/m³ | Near 0 °C crystals are wet and stick; JMA ~83–91 kg/m³ around 0 °C for *new* snow, but wet/settled snow is denser. 15–25% *liquid water* would be slush. | Warm, moist-to-wet snow: 150–300 kg/m³ **[design]**, cohesive clumps |
| Wind slab / breakable crust | cohesive top over soft snow | Wind slab = cohesive drifted layer, often on lee slopes, can sit over weak layers | Surface hardness high, break threshold, hollow sound, cracks propagate **[design]** |

### 1.7 Snow Weather-to-Physics Table **[design: game tuning values, not measured constants]**

Inputs: air temperature \`tempC\`, relative humidity \`humidityPct\`, wind \`windKph\`, plus (optionally) riming. Output values are **starting points for the debug sliders**; Jory tunes them by feel with the Xbox controller.

**Step 1: estimate density** (anchored to the JMA table, then adjusted):

\`\`\`
baseDensity(tempC):  >= 0 -> 90 | -1 -> 75 | -3 -> 58 | -6 -> 50 | <= -12 -> 42     (kg/m3, interpolate between)
density = baseDensity + humidityAdjust + windAdjust + rimingAdjust
  humidityAdjust: higher humidity in the storm -> more riming/branching; use +0..15 kg/m3 as humidity goes 60% -> 100%
  windAdjust:     +0..25 kg/m3 as wind goes 0 -> 50 km/h (wind breaks and packs crystals)
  rimingAdjust:   +0..40 kg/m3 for heavy riming / graupel
clamp density to 35..350 kg/m3
\`\`\`

**Step 2: map density and wetness to feel parameters** (0–1 unless noted):

| Parameter | Meaning | Rule of thumb |
| --- | --- | --- |
| \`density\` | kg/m³ | from Step 1 |
| \`buoyancyLift\` / \`planingLift\` | how strongly speed lifts the ski | high for low density and dry snow; falls as density rises. e.g. 1.0 at 40 kg/m³ → 0.3 at 250 kg/m³ |
| \`dragCoeff\` / \`lateralDrag\` | resistance to moving through and across the snow | grows with density × sink depth (Mössner: force ∝ displaced volume) |
| \`sinkDamping\` | how much the snow cushions the sink | low (soft, quick sink) for cold dry; higher and "sticky" for wet |
| \`clumpSize\` | size of thrown snow chunks | small, separate grains when cold and dry; large sticky clumps when moist/wet (liquid water > 0) |
| \`plumeHangTime\` | seconds the cold-smoke cloud hangs | longest for cold, dry, light snow (several seconds); short for wet, heavy snow |
| \`bermHeight\` | height of pushed-up ridges beside tracks | moderate for dry light snow (berms collapse easily); higher, crisper berms for slightly cohesive snow; heavy wet snow makes chunky, lumpy berms |
| \`sluffTriggerAngle\` | slope angle where loose snow starts sliding | lower (easier sluff) for cold, dry, low-cohesion snow; higher for cohesive snow; wet snow sluffs as heavy slow slides **[design]** |
| \`cohesion\` | how much snow holds together | near 0 for cold dry; rises as temperature approaches 0 °C and with wind packing |
| \`crustStrength\` | surface break threshold | 0 unless a crust/wind-slab layer is present; set by wind + melt-freeze history |

**Preset rows (starting points):**

| Preset | tempC | humidityPct | windKph | density (kg/m³) | planingLift | lateralDrag | clumpSize | plumeHangTime (s) | bermHeight | sluffTriggerAngle |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Champagne cold-smoke | −15 | 60 | 5 | 35–45 | 1.0 | 0.25 | tiny | 4–6 | low, soft | low |
| Hokkaido blower | −8 | 75 | 10 | 45–70 | 0.9 | 0.35 | small | 3–4 | medium, soft | low–medium |
| Settled / wind-packed | −6 | 70 | 35 | 90–140 | 0.6 | 0.6 | small–medium | 1–2 | crisp | medium |
| Heavy coastal / wet | −1 | 95 | 10 | 180–300 | 0.3 | 1.0 | large clumps | < 1 | chunky | wet slides |
| Wind slab / breakable crust | any, after wind | — | 40+ | surface layer dense | breaks then sinks | spikes on break | plates/blocks on break | low | sharp broken edges | slab release possible |

All numbers in the preset rows are **[design]** starting values chosen to be consistent with the density ranges above; none is a measured game or lab value.

---

## 2. How *Steep* (2016) and best-in-class games built snow

### 2.1 *Steep*, Ubisoft Annecy (2016)

- **Engine and platforms:** AnvilNext 2.0; PlayStation 4, Windows, Xbox One; released 2 December 2016. Source: Wikipedia, *Steep (video game)* — https://en.wikipedia.org/wiki/Steep_(video_game)
- **Engine origin:** Game director Arnaud Ragot said the team used "the Ghost Recon Wildlands engine", which "helps as far as capturing the details of the terrain", and "a new procedural generation technology": they set the big shapes of peaks like Mont Blanc, then defined rules to generate the mountain procedurally. Source: GamesBeat interview, 9 Nov 2016 — https://gamesbeat.com/how-ubisoft-built-a-mountain-and-then-created-a-video-game-around-it/
- **World design:** World director Renaud Person said the mountains were inspired by real ranges and built from observed geological rules, but not reproduced exactly, because the goal was "maximum fun" and "the maximum crazy topology". Source: Gamereactor interview, 14 Oct 2016 — https://www.gamereactor.eu/the-mountains-of-steep-designed-for-maximum-fun/
- **Snow deformation, as reviewers saw it:** IGN: "One of the best things about it is the dynamic terrain deformation, which allows you to leave ruts in the powder as you blast down the slopes. It's detailed enough that you can see the trail from each individual ski and pole separately." — https://www.ign.com/articles/2016/12/07/steep-review . Eurogamer: "The snow crunches beautifully beneath you, carved into lines and abstract tangles." — https://www.eurogamer.net/steep-review
- **What was *not* found:** a public Ubisoft Annecy GDC talk or engineering article describing Steep's snow deformation technique, snow shading/sparkle or particle systems. So this doc does **not** state how Steep implemented those internally, or which specific hardware limits held it back. What can be said from the sources: it targeted PS4/Xbox One-generation hardware, and its snow is praised for tracks, not for deep powder that swallows the rider. **[inference]** Jory's own Steep clip is the right place to judge the powder feel directly.

### 2.2 AAA benchmarks

- **God of War Ragnarök (Santa Monica Studio).** Paolo Surricchio (Senior Staff Rendering Programmer) explained that God of War (2018) used **screen-space parallax mapping** for snow, which had drawbacks and artifacts that couldn't be mitigated, and was time-consuming to set up. For Ragnarök they switched to **geometry displacement with hardware tessellation**, because parallax is a pixel-shader technique while displacement acts on vertices/geometry and avoids the screen-space limits. A **top-down alpha mask is generated at runtime and written by VFX** as characters move; **VFX cards and models are spawned and bounce and collide with the displaced geometry (GPU collision)**; physics objects can carve through snow. For performance on base PS4 they split terrain meshes into sub-chunks ("meshlets"), used a compute shader for camera culling and to decide which chunks were inside the displacement area, and drew each terrain mesh with two draw calls (tessellated and non-tessellated). He presented this at GDC 2023, *"Advanced Graphics Summit: Reinventing the Wheel for Snow Rendering"*. Source: 80 Level interview, 16 Oct 2023 — https://80.lv/articles/santa-monica-s-senior-programmer-on-how-god-of-war-ragnar-k-s-snow-system-was-made
- **Horizon Zero Dawn: The Frozen Wilds (Guerrilla, 2017).** Digital Foundry: the expansion debuted "new snow deformation technology". Aloy and other entities "carve up the landscape", leaving "lengthy indents in the powder" that "persist for quite some time"; as snow deforms, grass textures become visible beneath; her animation adjusts, feet kick up snow, and snow textures are applied to her model; thick snow showers use "lit snow particles". — https://www.digitalfoundry.net/articles/digitalfoundry-2017-horizon-the-frozen-wilds-is-an-unmissable-tech-showcase
- **Red Dead Redemption 2 (Rockstar, 2019 PC).** Digital Foundry: snow builds up as a caked texture on characters; blizzards combine fog, depth of field and fast particles near the screen; surface detail via normal maps; "tiny glint reflections on the snow surface"; "GPU-based tessellation deforms snow upon contact much in the same way as Arkham Origins". It also notes Batman: Arkham Origins (2013) used dynamic parallax on consoles and real tessellated geometry with DX11 on PC. Source: Digital Foundry, *The Evolution of Snow Rendering in Decades of PC Games*, 11 Dec 2025 — https://www.digitalfoundry.net/features/the-evolution-of-snow-rendering-in-decades-of-pc-games
- **Disney's *Frozen* / MPM snow.** Stomakhin, Schroeder, Chai, Teran & Selle, *A Material Point Method for Snow Simulation*, SIGGRAPH 2013: an elasto-plastic continuum model on a hybrid Eulerian/Lagrangian Material Point Method, able to show wet or dense snow with both solid- and fluid-like behaviour, fracture and character interaction. — https://disneyanimation.com/publications/a-material-point-method-for-snow-simulation/ . This is an offline film technique. **[inference]** Full MPM is not a practical real-time budget for a game on a T4; use it as the reference for *behaviour* (snow that fractures, clumps, piles and flows) and approximate it with a heightfield plus particles.
- **Sparkle / glints.** Wang, Deng & Holzschuch, *Real-Time Glints Rendering with Prefiltered Discrete Stochastic Microfacets*, Computer Graphics Forum 39(6), 2020: a GPU-friendly prefiltered glint model, naming snow as one of the sparkling materials, with about 10 ms added per frame at full HD. — https://inria.hal.science/hal-03156230v1 . **[design]** For JAPOW a cheaper noise-based sparkle (sparkle when a noise-derived microfacet direction aligns with the view/light) is enough and fits the film look; the POM/compute-shader snow deformation write-up by Philip Bäcklund describes that kind of noise sparkle and cites God of War and The Last of Us Part II as parallax-based snow references — https://lillabofinken.github.io/1_SnowDeformation.html

### 2.3 The NVIDIA T4

NVIDIA lists the T4 (Turing) with **2,560 CUDA cores, 8.1 TFLOPS FP32, 16 GB GDDR6, 320+ GB/s memory bandwidth, 70 W**. — https://www.nvidia.com/en-us/data-center/tesla-t4/ . **[inference]** 16 GB is plenty for large deformation maps and particle buffers; 8.1 TFLOPS is modest by 2026 desktop standards, so spend budget on the snow near the skier and keep distant snow cheap.

### 2.4 Architecture recommendations for Devin on the T4 **[design]**

1. **Snow state as GPU textures around the player.** Keep a camera/skier-centred, clipmap-style set of textures: \`snowDepth\` (loose snow thickness), \`compression\` (packed snow), \`surfaceType\` (powder / wind slab / crust / tracked), and \`density\` or a snow-type ID. Write them with compute shaders. This follows the runtime-written top-down mask approach described for Ragnarök, extended from "mask" to real depth.
2. **Mass-conserving trenching and berms.** When the skis or boots remove snow along a track, don't just delete it: move a share of it sideways into berms and a share into particles/sluff. That gives the raised outside berms PROMPT.md asks for, and makes crossing old tracks physically different.
3. **Render the displacement as geometry near the skier.** Tessellate or densely grid the terrain within a radius of the skier and displace vertices by the snow textures (Ragnarök's lesson: geometry displacement avoids parallax artifacts and self-shadows correctly). Use parallax only for fine detail and far away. Only tessellate chunks inside the deformation area.
4. **Physics reads the same textures.** Sample \`snowDepth\`, \`compression\` and \`surfaceType\` under each ski for sink depth, drag and edge grip, so old tracks, skin tracks, crust and wind slab are *felt*, not just seen.
5. **Two-tier GPU particles** (as in PROMPT.md): compute-shader chunks/sluff with gravity, drag, curl-noise wind and collision against the displaced snow surface (Ragnarök collided VFX with displaced geometry on the GPU); plus lit, self-shadowed plume volumes for cold-smoke, with hang time driven by the weather table.
6. **Weather drives everything.** Feed \`tempC\`, \`humidityPct\`, \`windKph\` through section 1.7 to set density and the feel parameters, and expose both the weather inputs and the six Phase 1 sliders in the F5 debug menu.
7. **Shading for the ski-film look:** subsurface/wrap lighting for soft snow, sparkle strongest on cold dry snow in sun, darker compressed snow in tracks, and snow buildup on the skier and trees.
8. **Layered snowpack for crust/slab:** store a thin surface-layer strength separate from the loose layer below; when the ski load exceeds \`crustStrength\`, break it, drop the ski, and spawn plate-like chunks.
9. **Persistence:** keep tracks for the whole run (Horizon's persistent trails were singled out as convincing); optionally page out far regions at lower resolution.

### 2.5 Top ways JAPOW can beat 2016 *Steep* on snow

1. **Snow that changes with weather.** Temperature, humidity and wind change density, drag, float, clump size and plume hang time. No public source describes Steep varying snow physically this way.
2. **Real depth, trenches and berms that keep mass**, instead of ruts that are only visual. Tracks and skin tracks change the physics.
3. **Powder as a fluid layer with porpoise rhythm**: speed-dependent planing, sink, compression across the fall line, rebound on unweighting.
4. **GPU powder particles and cold-smoke plumes** that swallow the skier and white-room the lens, with chunks that fall, slide as sluff and settle.
5. **Snowpack layers**: wind slab and breakable crust over soft snow, with cracks and plates.

---

## 3. Sources (all opened while writing)

**Snow science**
- Libbrecht, *Guide to Snowflakes / Snow Crystal Morphology Diagram*, SnowCrystals.com — https://snowcrystals.com/morphology/morphology.html
- SnowWind Journal, *The Science of Powder (Part 2): Snow-liquid ratio* (quotes JMA table; Furano data) — https://www.ykhokkaido.com/en/blog/powder-science-02-slr/
- Kajikawa, Goto, Kanaya & Kikuchi (2004), *Multiple regression equations for the estimation of new snow density from meteorological elements*, Seppyo 66(5) — https://www.jstage.jst.go.jp/article/seppyo1941/66/5/66_5_561/_article/-char/en
- Wright, Comey, McCollister & Rheam (2016), *Estimation of New Snow Density Using 42 Seasons of Meteorological Data from Jackson Hole Mountain Resort*, ISSW 2016 — https://arc.lib.montana.edu/snow-science/objects/ISSW16_P4.05.pdf
- Avalanche.org, *Water content* — https://avalanche.org/avalanche-encyclopedia/snowpack/snow-metamorphism/melt/water-content/
- Avalanche.org, *Wind Slab* — https://avalanche.org/avalanche-encyclopedia/avalanche/avalanche-problems/wind-slab/
- PowderWeGo, *Hokkaido's Powder: the Driest Snow in Japan* — https://www.powderwego.com/en/post/why-is-hokkaido-s-snow-the-best-in-the-world
- Skiing Hokkaido, snowflake size, temperature and moisture — https://www.skiing-hokkaido.com/article/goodsnow_hokkaido/
- Wu et al. (2006), *Lift mechanics of downhill skiing and snowboarding*, PubMed abstract — https://pubmed.ncbi.nlm.nih.gov/16775556/
- Mössner et al. (2013), *Measurement of mechanical properties of snow for simulation of skiing*, Journal of Glaciology 59(218) — https://www.cambridge.org/core/services/aop-cambridge-core/content/view/00DD7880EF30BFB651D61146B3EFC3FA/S0022143000203870a.pdf

**Games and rendering**
- Wikipedia, *Steep (video game)* — https://en.wikipedia.org/wiki/Steep_(video_game)
- GamesBeat, *How Ubisoft built a virtual mountain and then created a video game around it* (2016) — https://gamesbeat.com/how-ubisoft-built-a-mountain-and-then-created-a-video-game-around-it/
- Gamereactor, *The mountains of Steep designed for "maximum fun"* (2016) — https://www.gamereactor.eu/the-mountains-of-steep-designed-for-maximum-fun/
- IGN, *Steep Review* (2016) — https://www.ign.com/articles/2016/12/07/steep-review
- Eurogamer, *Steep review* — https://www.eurogamer.net/steep-review
- 80 Level, *Santa Monica's Senior Programmer on How God of War Ragnarök's Snow System Was Made* (2023) — https://80.lv/articles/santa-monica-s-senior-programmer-on-how-god-of-war-ragnar-k-s-snow-system-was-made
- Digital Foundry, *Horizon: The Frozen Wilds is an unmissable tech showcase* (2017) — https://www.digitalfoundry.net/articles/digitalfoundry-2017-horizon-the-frozen-wilds-is-an-unmissable-tech-showcase
- Digital Foundry, *The Evolution of Snow Rendering in Decades of PC Games* (2025) — https://www.digitalfoundry.net/features/the-evolution-of-snow-rendering-in-decades-of-pc-games
- Disney Animation, *A Material Point Method for Snow Simulation*, SIGGRAPH 2013 — https://disneyanimation.com/publications/a-material-point-method-for-snow-simulation/
- Wang, Deng & Holzschuch (2020), *Real-Time Glints Rendering with Prefiltered Discrete Stochastic Microfacets*, CGF 39(6) — https://inria.hal.science/hal-03156230v1
- Philip Bäcklund, *Snow Deformation* (compute-shader heightmap, POM, noise glitter) — https://lillabofinken.github.io/1_SnowDeformation.html
- NVIDIA, *T4 Tensor Core GPU* specifications — https://www.nvidia.com/en-us/data-center/tesla-t4/

## 4. Open questions for Jory
- Should the default Hokkaido preset be the lighter measured Furano-type snow (under ~40 kg/m³) or the brief's 80–120 kg/m³ "blower fluff"?
- Which weather presets should be selectable in game (storm day, cold clear morning, warm spring snow, windy ridge)?
