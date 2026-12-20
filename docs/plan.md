# JAPOW Snow Gym · Phase 0 proposal

Use Unreal Engine 5 on Windows. Follow a skier on two skis with an Xbox controller across a 400 m whitebox slope. Include rock ribs, bumps, rollers and dips, plus a uniform lane for measuring float. Review a clip at each step.

1. **Snow depth and tracks.** Vary cover from thin crust over rock to sheltered 1–1.5 m pockets. Adjust depth in F5. Replay [Hokkaido weather](snow-gym/weather.md) to deposit snow, redistribute it with wind and let it settle. Track density, liquid water, crust and compression by layer. Show heatmaps and revisit both tracks. Check the Kutchan storm adds 6.00 ± 0.01 kg/m² in a closed test at two grid resolutions, including settlement, banks and tile reloads. [Source audit](snow-gym/code-audit.md)
2. **Ski physics.** Sweep both skis across the terrain. Compute support, pitch and ploughing drag from one [pressure distribution](snow-gym/ski-contact.md). With spray off, accelerate then slow. Measure sink from undisturbed snow, clearance above rock, load and energy. Check for sustained float and renewed sink. Repeat over a packed track and a shallow bump. Compare 60 and 120 Hz with a 240 Hz reference. Propose ≤5% change in mean sink, drag and turn radius on a smooth section, plus zero missed rock contacts.
3. **Snow rendering.** Displace a near-field mesh from the same [persistent snow field](snow-gym/simulation-methods.md). Check trench walls and raised banks in side light. Compare restored tiles to resident copies.
4. **Effects and sound.** Drive Niagara spray and surface audio from displaced mass and moisture. Require identical physics traces with effects on and off. Profile the [Windows T4](snow-gym/unreal-t4.md) at 1080p through peak spray and tile crossings. Target warm p99 frame time ≤16.67 ms.

Before the carve, run the [powder balance and drag tests](snow-gym/powder-trim.md). Check that the skier can lighten the tips, ride through a dip and regain pressure smoothly. Measure how much speed the snow takes out of a straight descent.

Run the [Steep skiing benchmark](snow-gym/steep-benchmark.md) to compare linked turns, drift, slice carves and sustained presses with a controller.

## Snow Gate

Record one timed controller carve. Reset the slope and replay it in both [presets](snow-physics-research.md) with identical terrain, depth map, mass, skis, starting pose, entry speed, seed and camera. Freeze weather and settlement. Let speed and line diverge after entry.

- **Champagne Cold-Smoke** — −15 °C, 60% RH, 35–45 kg/m³. Aim for soft banks, a muffled hush and a plume lasting 4–6 seconds.
- **Heavy Coastal/Wet** — −1 °C, 95% RH, 180–300 kg/m³. Initialize a [settled wet layer](snow-gym/snow-mechanics.md). Aim for lumpy banks, a heavier scrape and clumps falling in under one second.

Those are design targets. Measure which ski run sinks deeper and how each rebounds. Show both heatmaps and synchronized footage at entry, apex and release. Compare speed, line, bed clearance and trench profiles. Ask a powder skier to judge a blind controller run. Jory reviews the evidence before Phase 2.
