# Snow Gym · What supports an edge?

Two patches with equal depth and density can resist a ski differently. Extend the [weather layers](weather.md) with loading history, resistance to compression, shear strength and crust state. Keep total density in kg/m³, dry density in kg of ice per bulk m³, and liquid water as a percentage of bulk volume.

## Calibration limits

- **Compression.** In slow tests at −6 °C, three fresh cold samples at 75–118 kg/m³ reached roughly 5 kPa at 32% axial strain. The imposed speed was 3.5 μm/s. Use the curve to check slow loading. A moving ski in 35–45 kg/m³ powder needs separate evidence. [Wang and Baker, figures 4–5](https://doi.org/10.1002/2013JD020352)
- **Hardness.** On groomed slopes, Mössner et al. fitted normal force to hardness times displaced volume. The measured density range of 420–620 kg/m³ showed little predictive value for hardness. Keep normal resistance and the shear threshold separately tunable. [Mössner et al., figures 5–11 and equation 12](https://doi.org/10.3189/2013JoG13J031)
- **Wetness.** At fixed dry density and grain class, the fitted peak shear index changes by `exp(−0.235 × Δθ)` for a change of Δθ percentage points of volumetric liquid water. From 0 to 4% that gives ~0.391 times the original value. Treat this as a test of the empirical fit. Dynamic drag after sliding begins is a different measurement. [Yamanoi and Endo, §3.3, equations 7–10](https://doi.org/10.5331/seppyo.64.443)

## Correcting the Heavy Wet setup

With −1 °C, 95% humidity and 10 km/h wind, the [repo’s fresh-snow heuristic](../snow-physics-research.md) gives `75 + 13.125 + 5 + (0…40)` or 93.125–133.125 kg/m³. The Heavy Wet target of 180–300 kg/m³ requires a pre-existing denser layer. Initialize it explicitly with a wetness value, then track settling, drainage and refreezing. Air humidity alone cannot set liquid content.

## Isolated tests

Press a plate, unload, then repeat over the same patch. Log residual depth, bulk density and work over the cycle. Reject mass gain or more mechanical energy returned than supplied. Repeat a lateral blade sweep at fixed geometry while varying only wetness. Record peak shear separately from sliding drag before comparing the full cold and wet presets.
