## Stack position & base branch

- Stack: <!-- e.g. Stack 2/4 -->
- Base branch: <!-- e.g. phase-1/01-terrain -->
- Parent / child PRs: <!-- links -->
- Child Devin session (if a child built this): <!-- link -->

## Target & Reference

- What this PR is meant to achieve, in one or two sentences:
- Reference frames / clips used (paths in `references/` or links):
- Side-by-side: in-game screenshot or frame next to the reference:

## Modeling / Assets

- Assets, models or effects added or changed:
- Scale, style and performance budget respected? Notes:

## Playtest (controller + bots)

- Build launched on the Windows NVIDIA T4 VM:
- Controller used (real Xbox controller / virtual or keyboard fallback):
- Bot / automated test results:
- Gameplay clip or screenshots attached:

## Iteration & Before/After Clips

- What changed from the previous iteration:
- Before clip / screenshot:
- After clip / screenshot:
- Known issues or things to check:
- `decisions.tsv` updated if a feel or look call was made:

## Snow-First Check (primary priority)

- Snow subsystem this PR touches (`SnowField` / `SkiSnowSolver` / `SnowRenderer` / `SnowFX` + `SnowAudio` / none):
- Reads snow from the shared `SnowField` (depth, density kg/m³, liquid water %, crust, deformation), with density and liquid water kept separate? Notes:
- Debug evidence (SnowField heatmap, force-vector overlay, slider values):
- Studio pipeline stage (Phase 1 Snow Gym / Phase 2 vertical slice / Phase 3 full bowl):

### Snow Gate (required before Phase 2 starts)

- Side-by-side Snow Gym clip of the **exact same carve** attached:
  - Champagne Cold-Smoke (−15 °C, 60% RH, 35–45 kg/m³):
  - Heavy Coastal/Wet (−1 °C, 95% RH, 180–300 kg/m³):
- Visibly distinct between the two presets?
  - Sink depth:
  - Porpoise rebound:
  - Trench / berm profile:
  - Plume hang time (4–6 s cold smoke) vs heavy fast-dropping clumps (< 1 s):
- `SnowField` debug heatmap for both presets attached:
- Snow Gate approved by Jory (yes / no / not yet):
