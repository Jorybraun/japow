# Powder balance, float and downhill resistance

Can a skier ease back a little, feel the tips come up, then let the skis travel underneath them into the next turn? Can they point down a steep face and feel the powder resist them even with the edges flat? Test both with spray, camera shake and rumble off.

## What the skier sees

In [LodgeRaven's powder run](https://x.com/LodgeRaven/status/2134557577908474166/video/1), sample the 39.26 s video every 0.5 s. Times are playback times.

- **6–8.5 s.** Tips visible, skis buried in a bank, skier rising with two tracks behind, then tips visible again as the legs fold. Watch the feet move relative to the hips.
- **22–24.5 s.** The tips break through while much of the legs stays buried. The skis disappear again in the next pulse of snow.

Use these sequences for the rhythm of loading and release. The moving camera, terrain and occlusion leave actual penetration, boot pressure, slope, speed and density unknown. A visible tip can mean pitch, local relief, or the whole ski rising. A quiet torso can hide a large change in leg load.

## Apply a moment through the boots

Take downhill as positive x and the outward slope normal as positive y. Along the ski, s increases from tail to tip with zero under the boot. Pitch θ is positive nose up. Measure depth normal to the slope. In a planar layer of angle β, convert vertical thickness Hᵥ to H = Hᵥ cos β before using it for geometry. Keep the weather mass budget per horizontal area.

For positive aft demand e in metres, model an equivalent nose-up couple M = W e at the binding, where W is the total slope-normal boot load. An effective 6 cm lever means a moment of 0.06 W N·m for W in newtons. Hip travel and the lever are different quantities. In the full skier, derive the load and moment from the legs, apply equal and opposite reactions to the rider, and count active leg work. Use either the shifted load or its equivalent couple once.

For each moving strip i with area Aᵢ, center (xᵢ,yᵢ) relative to the boot and local base angle αᵢ including rocker and flex, use the [pressure hypothesis](ski-contact.md). Let **n**ᵢ = (−sin αᵢ, cos αᵢ), **v**ᵢ include pitch and flex velocity relative to the snow, and zᵢ be penetration into the current deformable surface.

```text
uᵢ = max(0, −vᵢ · nᵢ)
pᵢ = Kᵢ (zᵢ / Hᵢ)^n + Cᵢ ρᵢ uᵢ²         for 0 < zᵢ < Hᵢ
Fᵢ = pᵢ Aᵢ nᵢ
S  = Σ Fᵢy                                support [N]
Dₚ = −Σ Fᵢx                               pressure resistance [N]
I θ̈ = M + Σ (xᵢ Fᵢy − yᵢ Fᵢx)             rigid ski pair about fixed boot pivot
```

K is in Pa, density ρ in kg/m³, C and n dimensionless. Use zero pressure in air and a separate bed contact at the depth limit. Use each ski's center of mass and include binding forces for free-body dynamics. During unloading, limit recoverable work to stored elastic energy in ski and snow. Compaction and displaced mass consume work. The closing term dissipates CᵢρᵢAᵢuᵢ³ watts. A second lift force from the same displaced snow would double count it.

## Check a solvable case

Use two identical straight rigid skis fully immersed at fixed pitch, steady depth d under the boot, total width B and length L, symmetric about the boot. Ignore ski mass separately, take W = mg cos β, choose n = 1 and move at speed v down the slope. Then z(s) = d − s sin θ and u = v sin θ for nose-up travel. Integrate over −L/2 to L/2.

```text
S = B L cos θ [K d/H + C ρ (v sin θ)²] = W
snow moment = B ∫ s p(s) ds = −K B L³ sin θ / (12 H)
sin θ = 12 W e H / (K B L³)
d = (H/K) [W/(B L cos θ) − C ρ (v sin θ)²]
tip depth = d − (L/2) sin θ        tail depth = d + (L/2) sin θ
Dₚ = W tan θ                       a = g sin β − Dₚ/m
```

Here a is the instantaneous downhill acceleration with only pressure resistance. Stop using this solution when an end leaves the snow or touches the bed. A real upturned shovel can have positive local incidence even at zero boot pitch.

Run `python scripts/powder_trim.py` from the repo root. It checks support, moment and absorbed power by integrating 1,024 strips at 6, 12 and 18 m/s. The following **illustrative** inputs exercise the equations. K and C are uncalibrated. The [Niseko study](ski-contact.md) motivates the ski length and density only.

Use m = 80 kg, g = 9.81 m/s², β = 30°, L = 1.75 m, B = 0.22 m, H = 1.20 m, ρ = 45 kg/m³, K = 16 kPa and C = 1. At 12 m/s the total normal load is 680 N and gravity pulls downhill with 392 N.

| Aft lever | Pitch | Tip depth | Mid depth | Tail depth | Pressure drag | Acceleration |
|---|---|---|---|---|---|---|
| 0 cm | 0° | 13.24 cm | 13.24 cm | 13.24 cm | 0 N | 4.905 m/s² |
| 6 cm | 1.78° | 10.48 cm | 13.20 cm | 15.92 cm | 21.2 N | 4.64 m/s² |
| 12 cm | 3.57° | 7.63 cm | 13.08 cm | 18.52 cm | 42.4 N | 4.38 m/s² |

At 6 cm aft, the tips rise about 28 mm while the middle rises only 0.4 mm. At fixed lever this model predicts constant pressure drag across speeds and zero pressure drag when flat. **It fails to explain the desired straight-line speed control.** Raising C alone changes depth but leaves Dₚ fixed in this limit.

## Where the missing resistance could come from

First measure Dₚ with a curved shovel, flex and partial immersion. Separately measure base sliding, air drag, and snow striking exposed boots and legs. A candidate term for the last contribution is Dᵦ = ½ ρ Cᵦ Aᵦ v², with dimensionless Cᵦ and projected area Aᵦ in m² facing incoming snow. Exclude the channel already cleared by the skis. Use zero for clear boots. Compare matched tows with and without a boot-shaped obstruction before fitting that term.

```text
m dv/dt = mg sin β − D(v)          D = Dₚ + Dᵦ + Dslide + Dair
stable coasting speed v* requires D(v*) = mg sin β and dD/dv > 0 there
```

At 12 m/s and 6 cm aft, holding speed would require another 371 N. Assigning all of that to boots would require Cᵦ Aᵦ ≈ 0.115 m². Compare against actual immersion and tow data. Reject an implausible fit. If no stable crossing exists in the measured range, report continued acceleration. Never clamp speed to force a comfortable descent.

## Controller experiments

1. **Trim.** Replay centered, slight aft and further aft on fresh lanes with equal entry speed. Log tip, mid and tail depth relative to undisturbed snow, boot moment, support, pitch and minimum bed clearance. Repeat over a shallow roller. Reject a float claim if only the tips rise or the bed carries the load.
2. **Coast.** On a uniform 30° lane, release all braking. Repeat in tracked and untouched snow, then in both [Snow Gate presets](../plan.md). Match initial pose, skis, mass, speed, input and weather freeze. At equal speed compare inferred total resistance m(g sin β − dv/dt) against logged forces. Fit on fresh runs, hold back independent runs, and report uncertainty. Test the squared-speed term separately at fixed immersion and pitch.
3. **Release.** Load into a dip, ease off and link the next turn. Log the timing of peak pressure, maximum sink and tip emergence. Check the change in kinetic, gravitational and elastic energy against leg work and dissipation. Reject free rebound energy. Recheck at 60, 120 and 240 Hz.
4. **Feel.** Randomize preset order with a powder skier. Ask when the tips feel light and whether the rider can aim downhill without fighting the controls. Record their answer before showing telemetry. Keep subjective confidence separate from force calibration.
